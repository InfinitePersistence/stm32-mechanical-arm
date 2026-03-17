# STM32 Mechanical Arm Serial Control Project

一个基于 STM32F103C8T6 的 6 轴机械臂控制项目，支持：

- 串口指令控制
- 蓝牙串口控制
- 舵机角度控制
- 动作组录制与存储
- W25Q64 Flash 存储
- Modbus 通信扩展

## 1. 项目简介

本项目用于实现一个基于 STM32 的机械臂控制系统，通过串口/蓝牙接收上位机命令，驱动多路舵机完成指定动作，并支持动作组存储与回放。

## 2. 功能特性

- 6 路舵机 PWM 控制
- 串口命令解析
- 蓝牙透传控制
- 动作组写入/读取/执行
- 外部 Flash 数据存储
- 可扩展 Modbus 通信

## 3. 硬件平台

- MCU: STM32F103C8T6
- Servo: SG90 / 金属舵机
- Flash: W25Q64
- Bluetooth: 串口蓝牙模块
- 开发环境: Keil MDK + 标准外设库

## 4. 工程结构

```text
firmware/      STM32 工程源码
docs/          项目文档
tools/         上位机脚本/测试工具
```