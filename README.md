# mini-lsm

从零实现一个 **LSM-Tree 键值存储引擎**（C++17）。

## 项目目标

理解并实现 LSM-Tree 的核心机制：

| 模块 | 作用 |
|---|---|
| **MemTable**（跳表） | 内存中的有序表，写入先落这里 |
| **WAL** | 预写日志，保证崩溃后数据可恢复 |
| **SSTable** | 有序的磁盘文件，含布隆过滤器与稀疏索引 |
| **Compaction** | 合并 SSTable，控制读放大与空间放大 |
| **读路径** | MemTable → L0 → L1… 逐层查找 |

## 为什么用 LSM 而不是 B+ 树

| | B+ 树（InnoDB） | **LSM（本项目）** |
|---|---|---|
| 写方式 | 原地更新，随机写 | **追加写，顺序写** |
| 写放大 | 页分裂导致随机写 | 顺序写，写放大低 |
| 读放大 | 低（一次查找 3 层） | **高（要查多层）** |
| 适合 | 读多写少、事务 | **写多读少、高吞吐** |

## 目录结构

```
mini-lsm/
├── CMakeLists.txt
├── include/          # 头文件（模板必须放这里）
│   └── skiplist.h
├── src/              # 实现与测试
│   └── skiplist_test.cpp
└── data/             # 运行时产生的数据文件（已 gitignore）
```

## 构建与运行

```bash
cmake -S . -B build -DCMAKE_EXPORT_COMPILE_COMMANDS=ON
cmake --build build
./build/skiplist_test
```

## 进度

- [x] 工程骨架
- [ ] **W1：跳表 MemTable**
- [ ] W2：WAL
- [ ] W3：SSTable
- [ ] W4：读路径
- [ ] W5：Compaction
- [ ] 寒假：性能优化 + 压测
