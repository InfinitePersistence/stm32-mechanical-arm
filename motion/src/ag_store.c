#include "ag_store.h"
//action group store
#include "w25q64.h"
#include <string.h>
#include <stdint.h>

/*
  ====== Flash布局（W25Q64 8MB）======
  0x000000 - 0x00FFFF   索引区（64KB，16个4KB扇区）
	
  0x010000 - 0x7FFFFF   数据区（动作组事件流，顺序追加）
*/

#define AG_FLASH_SIZE            (8UL * 1024UL * 1024UL)
#define AG_INDEX_BASE            0x000000UL
#define AG_INDEX_SIZE            0x010000UL
#define AG_DATA_BASE             0x010000UL

#define AG_SECTOR_SIZE           4096UL
#define AG_PAGE_SIZE             256UL

// 索引条目数量：每条 32B，则 64KB 可存 2048 条
#define AG_INDEX_ENTRY_SIZE      32UL
#define AG_INDEX_MAX_ENTRIES     (AG_INDEX_SIZE / AG_INDEX_ENTRY_SIZE)

// 索引有效标志（空擦除态是 0xFFFFFFFF）
#define AG_IDX_VALID             0xA5A5A5A5UL

// 舵机数量约束
#define AG_SERVO_MIN             0
#define AG_SERVO_MAX             5

// 写缓冲：1页=256B => 每条事件8B => 32条/页
#define AG_WRITE_BUF_SIZE        AG_PAGE_SIZE

#pragma pack(push, 1)

// 事件记录：每次 push 三个int
typedef struct {
    uint8_t  servo;      // 0-5
    uint8_t  rsv0;       // 保留
    int16_t  angle;      // 角度
    uint16_t time_ms;    // 时间
    uint16_t rsv1;       // 预留扩展（先写 0xFFFF）
} ag_evt_t;              // 8 bytes

// 索引条目：固定 32B
typedef struct {
    uint32_t valid;      // 0xA5A5A5A5 表示有效；0xFFFFFFFF 表示空（擦除态）
    uint16_t group_id;
    uint16_t rsv0;
    uint32_t data_addr;  // 数据起始地址
    uint32_t data_len;   // 数据总长度（字节）
    uint32_t evt_count;  // 事件条数
    uint32_t crc32;      // 对 data 区（事件流字节）CRC32
    uint32_t rsv1;       // 保留对齐/扩展
} ag_index_t;

#pragma pack(pop)

// ===== CRC32（标准以太网多项式 0xEDB88320，按字节更新）=====
static uint32_t crc32_update(uint32_t crc, const uint8_t *data, uint32_t len)
{
    crc = ~crc;
    for (uint32_t i = 0; i < len; i++) {
        crc ^= data[i];
        for (int b = 0; b < 8; b++) {
            uint32_t mask = -(crc & 1U);
            crc = (crc >> 1) ^ (0xEDB88320UL & mask);
        }
    }
    return ~crc;
}

// ===== 索引扫描：找最新 group_id、找空索引槽、找数据区 next_free =====
static int ag_find_latest_index(uint16_t group_id, ag_index_t *out, uint32_t *out_idx)
{
    ag_index_t e;
    int found = 0;
    uint32_t found_idx = 0;

    for (uint32_t i = 0; i < AG_INDEX_MAX_ENTRIES; i++) {
        uint32_t addr = AG_INDEX_BASE + i * AG_INDEX_ENTRY_SIZE;
        w25_read(addr, (uint8_t*)&e, sizeof(e));

        if (e.valid == 0xFFFFFFFFUL) {
            // 后面都是空（索引是顺序写入），可以提前结束
            break;
        }
        if (e.valid == AG_IDX_VALID && e.group_id == group_id) {
            found = 1;
            found_idx = i;
            if (out) *out = e;
        }
    }

    if (!found) return -1;
    if (out_idx) *out_idx = found_idx;
    return 0;
}

static int ag_find_free_index_slot(uint32_t *out_idx)
{
    ag_index_t e;
    for (uint32_t i = 0; i < AG_INDEX_MAX_ENTRIES; i++) {
        uint32_t addr = AG_INDEX_BASE + i * AG_INDEX_ENTRY_SIZE;
        w25_read(addr, (uint8_t*)&e, sizeof(e));
        if (e.valid == 0xFFFFFFFFUL) {
            *out_idx = i;
            return 0;
        }
    }
    return -1; // 索引满了
}

// 计算数据区 next_free：扫描所有有效索引，取最大 end
static uint32_t ag_calc_next_free_data_addr(void)
{
    ag_index_t e;
    uint32_t max_end = AG_DATA_BASE;

    for (uint32_t i = 0; i < AG_INDEX_MAX_ENTRIES; i++) {
        uint32_t addr = AG_INDEX_BASE + i * AG_INDEX_ENTRY_SIZE;
        w25_read(addr, (uint8_t*)&e, sizeof(e));

        if (e.valid == 0xFFFFFFFFUL) break;
        if (e.valid != AG_IDX_VALID) continue;

        uint32_t end = e.data_addr + e.data_len;
        if (end > max_end) max_end = end;
    }

		// 对齐到 4KB 扇区边界，避免新组擦除影响旧组
		max_end = (max_end + (AG_SECTOR_SIZE - 1)) & ~(AG_SECTOR_SIZE - 1);

    // 边界保护
    if (max_end < AG_DATA_BASE) max_end = AG_DATA_BASE;
    if (max_end >= AG_FLASH_SIZE) max_end = AG_FLASH_SIZE; // 让后续 begin 报错
    return max_end;
}

// ===== 写入上下文 =====
static struct {
    uint8_t  active;
    uint16_t group_id;
    uint32_t data_addr;        // 数据起始
    uint32_t write_ptr;        // 当前写指针
    uint32_t evt_count;
    uint32_t crc32;

    // 记录已擦除到哪里（扇区边界）
    uint32_t erased_until;     // 表示 [data_addr, erased_until) 已确保擦除

    // 写缓冲
    uint8_t  wbuf[AG_WRITE_BUF_SIZE];
    uint32_t wlen;             // wbuf当前有效长度
} g_w;

// ===== 读取上下文 =====
static struct {
    uint8_t  open;
    ag_index_t idx;
    uint32_t read_ptr;
    uint32_t read_count;
} g_r;

// 确保某一段写入区间已经擦除（按4KB扇区擦）
static int ag_ensure_erased(uint32_t addr, uint32_t len)
{
    if (len == 0) return 0;
    uint32_t end = addr + len;

    if (end > AG_FLASH_SIZE) return -1;

    // erased_until 初始为 data_addr（ag_begin里设置）
    while (g_w.erased_until < end) {
        uint32_t sector_base = g_w.erased_until & ~(AG_SECTOR_SIZE - 1);
        w25_erase_sector4k(sector_base);
        g_w.erased_until = sector_base + AG_SECTOR_SIZE;
    }
    return 0;
}

static int ag_flush_write_buffer(void)
{
    if (!g_w.active) return -1;
    if (g_w.wlen == 0) return 0;

    // 写入前确保擦除
    if (ag_ensure_erased(g_w.write_ptr, g_w.wlen) != 0) return -2;

    w25_write(g_w.write_ptr, g_w.wbuf, g_w.wlen);
    g_w.write_ptr += g_w.wlen;
    g_w.wlen = 0;
    return 0;
}

// ===== 对外：写入接口 =====
int ag_begin(uint16_t group_id)
{
    // 结束旧会话（防呆）
    if (g_w.active) return -10;

    // 计算 next_free
    uint32_t next_free = ag_calc_next_free_data_addr();
    if (next_free >= AG_FLASH_SIZE) return -11; // 空间不足

    // 初始化写入上下文
    memset(&g_w, 0, sizeof(g_w));
    g_w.active = 1;
    g_w.group_id = group_id;
    g_w.data_addr = next_free;
    g_w.write_ptr = next_free;
    g_w.evt_count = 0;
    g_w.crc32 = 0; // CRC 初始0，crc32_update内部会处理

    // 擦除进度从 data_addr 所在扇区开始
    g_w.erased_until = (g_w.data_addr & ~(AG_SECTOR_SIZE - 1));

    // 先确保第一扇区擦了（避免首次写卡在未擦区）
    if (ag_ensure_erased(g_w.data_addr, 1) != 0) {
        g_w.active = 0;
        return -12;
    }

    return 0;
}

int ag_push(int servo_id, int angle, int time_ms)
{
    if (!g_w.active) return -20;

    // 参数检查
    if (servo_id < AG_SERVO_MIN || servo_id > AG_SERVO_MAX) return -21;
    if (time_ms < 0) return -22; // 时间不允许负数（你们也可以改成允许）
    if (time_ms > 65535) return -23; // 本实现用 uint16_t 存 time_ms

    ag_evt_t ev;
    ev.servo  = (uint8_t)servo_id;
    ev.rsv0   = 0x00;
    ev.angle  = (int16_t)angle;
    ev.time_ms= (uint16_t)time_ms;
    ev.rsv1   = 0xFFFF;

    // 缓冲满则先 flush
    if (g_w.wlen + sizeof(ev) > AG_WRITE_BUF_SIZE) {
        int rc = ag_flush_write_buffer();
        if (rc != 0) return rc;
    }

    // 拷贝进缓冲
    memcpy(&g_w.wbuf[g_w.wlen], &ev, sizeof(ev));
    g_w.wlen += sizeof(ev);

    // 在线更新统计与CRC（CRC 对“事件流字节”）
    g_w.evt_count++;
    g_w.crc32 = crc32_update(g_w.crc32, (const uint8_t*)&ev, sizeof(ev));

    return 0;
}

int ag_end(void)
{
    if (!g_w.active) return -30;

    // flush 剩余缓冲
    int rc = ag_flush_write_buffer();
    if (rc != 0) {
        g_w.active = 0;
        return rc;
    }

    uint32_t data_len = g_w.write_ptr - g_w.data_addr;

    // 写索引：找空索引槽
    uint32_t slot = 0;
    if (ag_find_free_index_slot(&slot) != 0) {
        g_w.active = 0;
        return -31; // 索引区满
    }

    ag_index_t idx;
    memset(&idx, 0xFF, sizeof(idx)); // 保留字段用 0xFF 更符合Flash风格
    idx.valid     = AG_IDX_VALID;
    idx.group_id  = g_w.group_id;
    idx.data_addr = g_w.data_addr;
    idx.data_len  = data_len;
    idx.evt_count = g_w.evt_count;
    idx.crc32     = g_w.crc32;
    idx.rsv0      = 0xFFFF;
    idx.rsv1      = 0xFFFFFFFFUL;

    // 索引区写入前要确保索引扇区已擦：我们采用“顺序写”，要求索引区预擦或空白为0xFF
    // 如果你还没擦过索引区：第一次使用前请手动擦一次索引区（或在这里做自动擦除）。
    // 这里做一个安全处理：如果目标slot所在扇区不是0xFF，就先擦该扇区（但会清掉同扇区旧索引！）
    // 所以更推荐：你在系统首次启动时，专门擦一次索引区，或者永远只在0xFF处顺序写。
    // 下面实现假设索引区为空白(0xFF)并顺序追加（你现在就是这个用法）。
    uint32_t idx_addr = AG_INDEX_BASE + slot * AG_INDEX_ENTRY_SIZE;
    w25_write(idx_addr, (const uint8_t*)&idx, sizeof(idx));

    // 结束写会话
    g_w.active = 0;
    return 0;
}

// ===== 对外：读取接口 =====
int ag_open(uint16_t group_id)
{
    if (g_r.open) return -40;

    ag_index_t idx;
    if (ag_find_latest_index(group_id, &idx, NULL) != 0) return -41;

    // 基本合法性检查
    if (idx.data_addr < AG_DATA_BASE) return -42;
    if (idx.data_addr + idx.data_len > AG_FLASH_SIZE) return -43;
    if (idx.data_len % sizeof(ag_evt_t) != 0) {
        // 不是8字节对齐，说明数据格式不匹配或损坏
        return -44;
    }

    // CRC校验（开销：要把全部数据读一遍算CRC）
    // 如果你希望 open 很快，可以注释这段；如果你希望可靠，就保留。
    /*
		{
        uint32_t crc = 0;
        uint8_t  buf[AG_PAGE_SIZE];
        uint32_t left = idx.data_len;
        uint32_t p = idx.data_addr;

        while (left) {
            uint32_t n = (left > sizeof(buf)) ? sizeof(buf) : left;
            w25_read(p, buf, n);
            crc = crc32_update(crc, buf, n);
            p += n;
            left -= n;
        }
        if (crc != idx.crc32) return -45; // 数据损坏
    }*/

    memset(&g_r, 0, sizeof(g_r));
    g_r.open = 1;
    g_r.idx = idx;
    g_r.read_ptr = idx.data_addr;
    g_r.read_count = 0;
    return 0;
}

int ag_next(int *servo_id, int *angle, int *time_ms)
{
    if (!g_r.open) return -50;
    if (!servo_id || !angle || !time_ms) return -51;

    if (g_r.read_count >= g_r.idx.evt_count) {
        return 0; // 正常结束
    }

    ag_evt_t ev;
    w25_read(g_r.read_ptr, (uint8_t*)&ev, sizeof(ev));
    g_r.read_ptr += sizeof(ev);
    g_r.read_count++;

    *servo_id = (int)ev.servo;
    *angle    = (int)ev.angle;
    *time_ms  = (int)ev.time_ms;
    return 1;
}

void ag_close(void)
{
    memset(&g_r, 0, sizeof(g_r));
}

int ag_get_open_info(uint16_t *group_id, uint32_t *count, uint32_t *data_len)
{
    if (!g_r.open) return -60;
    if (group_id) *group_id = g_r.idx.group_id;
    if (count)    *count    = g_r.idx.evt_count;
    if (data_len) *data_len = g_r.idx.data_len;
    return 0;
}

//全片擦除
void ag_format_all(void)
{
    // 擦索引区 64KB
    for (uint32_t a = 0x000000; a < 0x010000; a += 4096) {
        w25_erase_sector4k(a);
    }
    // 擦数据区前 64KB
    for (uint32_t a = 0x010000; a < 0x020000; a += 4096) {
        w25_erase_sector4k(a);
    }
}

