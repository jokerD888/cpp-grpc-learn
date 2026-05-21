# Lesson 05 · Client Streaming & Bidi Streaming

把剩下的两种 streaming 一起吃掉。

## 跑法

```bash
./scripts/lesson.sh 05
```

预期顺序：先看到 3 行 `[server] log: ...` + 一行 `[upload] lines=3 ...`；再看到 3 行 `[echo] <- server: echo: xxx`。

## 四种 RPC 形态总览

| 形态 | .proto | 客户端拿到的对象 | 服务端拿到的对象 |
|------|--------|------------------|------------------|
| unary | `(Req) returns (Rep)` | 直接 Rep | Rep* 输出参数 |
| server stream | `(Req) returns (stream Rep)` | `ClientReader<Rep>` | `ServerWriter<Rep>` |
| client stream | `(stream Req) returns (Rep)` | `ClientWriter<Req>` | `ServerReader<Req>` |
| bidi | `(stream Req) returns (stream Rep)` | `ClientReaderWriter<Req,Rep>` | `ServerReaderWriter<Rep,Req>` |

注意 bidi server 端模板参数顺序是 `<Write, Read>`，跟客户端反着——这是 grpc API 的历史包袱。

## Sync bidi 的死锁陷阱

同步 API 下，主线程同时 Write+Read 会自锁。**正确姿势**就是本课 client 这种：**起一个写线程，主线程读**。如果嫌麻烦，跳到第 09 课用 callback API，那边异步天然不锁。

## 自检练习

把 `demoUpload` 里的 `writer->WritesDone();` 删掉，再跑。看 server 端是不是一直挂在 `reader->Read(&line)` 上不返回？这就是 WritesDone 在协议里的作用——它是 HTTP/2 流的"半关闭"信号，没它对端不知道你写完了没。
