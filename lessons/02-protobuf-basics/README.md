# Lesson 02 · Protobuf 基础

不用 server/client，只演示 message 的全部能力：标量、enum、嵌套、repeated、map、oneof、optional、序列化、JSON 互转。

## 跑法

```bash
./scripts/lesson.sh 02
```

## 五个必须记住的点

| 点 | 一句话 |
|----|--------|
| **字段编号一旦发布不能改** | 改了等于换协议；要废弃就用 `reserved 5;` 占位 |
| **proto3 标量没 has_x()** | 想区分"没设"和"零值"必须加 `optional` 关键字 |
| **bytes 与 string** | string 强制 UTF-8 校验；bytes 不校验，存任意二进制用它 |
| **map 是语法糖** | 底层就是 `repeated KeyValue`，所以遍历无序 |
| **oneof 互斥** | set 一个会自动清掉同组其它字段；用 `xxx_case()` 判定当前是哪个 |

## 自检练习

1. 把 `i32` 设成 `-1`，序列化看几字节；改成 `sint32` 后再看。差几字节？为什么 zigzag 省了？
2. 删 `enum Color` 的 `COLOR_UNSPECIFIED = 0`，编译看报错——proto3 强制每个 enum 必须有 0 值，原因是反序列化时未知字段会落到默认值上。

## 有意暴露的坑

C++ 里 enum 的成员名前缀（`COLOR_RED` 而非 `RED`）是惯例，不是强制。但用 `RED` 会和 X11/Windows 的宏冲突——别问我怎么知道的。
