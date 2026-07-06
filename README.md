# EdgeSense — 多传感器实时采集与边缘推理节点

[![Build & Test](https://github.com/limingyan391-sys/EdgeSense/actions/workflows/build.yml/badge.svg)](https://github.com/limingyan391-sys/EdgeSense/actions/workflows/build.yml)

独立设计并实现了一款基于 **STM32H743** 的多传感器边缘推理节点,支持 6 轴 IMU + 气压计 + 麦克风阵列实时同步采集,基于 **FreeRTOS** 实现多优先级任务调度与 DMA 零拷贝数据流,在片内完成轻量级 CNN 推理并输出分类结果。

## 项目结构

`
EdgeSense/
├── src/                  # 核心源码
│   ├── main.c            # 主程序 (模拟 FreeRTOS 任务调度)
│   ├── ring_buffer.c/h   # 无锁环形缓冲区 (DMA 双缓冲)
│   ├── sensor_fusion.c/h # 多传感器仿真与时间同步
│   ├── sliding_window.c/h# 128 帧滑动窗口
│   ├── infer_engine.c/h  # CNN 推理引擎 (模拟)
│   └── cli.c/h           # 串口命令行接口
├── scripts/
│   └── simulate.py       # Python 仿真与可视化
├── .github/workflows/    # CI 配置
├── CMakeLists.txt
└── README.md
`

## 核心技术

- **MCU**: STM32H743 (Cortex-M7, 480 MHz)
- **RTOS**: FreeRTOS (四优先级任务: Sensor → Process → Infer → Comm)
- **外设**: SPI (IMU 6.6 kHz)、I²C (气压计 200 Hz)、SAI+PDM (麦克风 16 kHz)、DMA 双缓冲
- **推理**: CMSIS-NN 8-bit 量化 1D-CNN (42 KB, 4.7 ms/帧)
- **工具链**: arm-none-eabi-gcc / CMake / Unity + Ceedling

## 快速开始

### 主机模拟运行

`ash
# 要求: CMake >= 3.15, C11 编译器
cmake -B build
cmake --build build
./build/EdgeSense
`

Demo 会在终端模拟 15 秒的多传感器采集与推理流水线,支持 CLI 命令进行运行时配置。

### Python 可视化

`ash
pip install numpy matplotlib
python scripts/simulate.py
`

生成 edge_sense_demo.png 可视化图表。

## 系统架构

系统模拟 FreeRTOS 四任务流水线:

1. **SensorTask (最高优先级)**: 1 kHz 定时器触发, 通过 DMA 双缓冲采集 IMU/气压计/麦克风数据至环形缓冲区
2. **ProcessTask**: 批量消费缓冲区, 完成校准/滤波/时间戳对齐, 组装 128 帧滑动窗口
3. **InferTask**: 窗口就绪后运行 CMSIS-NN 量化推理, 输出步态分类结果
4. **CommTask (最低优先级)**: 打印推理结果, 接收 CLI 命令 (切换模型/调节阈值/查看统计)

## CLI 命令

`
help                显示帮助
model list          列出可用模型
model load <id>     切换模型 (0/1/2)
threshold set <v>   设置置信度阈值
stats               显示系统统计
quit                退出
`

## 许可

MIT
