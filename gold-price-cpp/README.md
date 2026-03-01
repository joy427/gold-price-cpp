# Gold Price Reader (C++)

一个用 C++ 写的当日金价查询小应用（命令行）。

## 功能

- 查询黄金价格（以 `GC=F` 作为 XAU/USD 近似代理）
- 可输出 USD 和 CNY
- 参数支持：
  - `--usd` 仅输出美元价格
  - `--cny` 仅输出人民币价格（按 USD/CNY 计算）

## 环境要求（Ubuntu）

- `g++` (支持 C++17)
- `cmake`
- `curl` 命令行工具

## 编译

```bash
cmake -S . -B build
cmake --build build -j
```

## 运行

```bash
./build/gold_price_reader
./build/gold_price_reader --usd
./build/gold_price_reader --cny
```

或直接：

```bash
./build_and_run.sh
```

## 说明

- 数据源：Yahoo Finance 接口
- `GC=F` 是 COMEX 黄金期货报价，不是现货金精确值；可作为“当日金价参考”
- 投资交易请以券商/交易所官方数据为准
