// === Lesson 02：Protobuf 序列化/反序列化 demo ===
// 没有 server/client，只演示 message 的填值、序列化、反序列化、JSON 互转。

// ── 概念点 ──
// 1. protobuf C++ 生成的访问器：标量用 set_x()/x()；repeated 用 add_x()/x(i)；嵌套用 mutable_x()。
// 2. 序列化产物是二进制（不可读），用 SerializeToString；JSON 是调试用，性能差。
// 3. optional 字段才有 has_x()；非 optional 标量没法区分"没设"和"零值"。

#include <iostream>
#include <string>

#include "types.pb.h"

// 谷歌 JSON 工具：proto ↔ JSON 互转。生产用 protobuf 二进制，JSON 仅调试/REST 网关
#include <google/protobuf/util/json_util.h>

int main() {
    // ── 填一个 Order ──
    basics::Order order;
    order.set_id("ORD-1001");
    order.set_tag(basics::COLOR_RED);

    // repeated：用 add_xxx 追加，返回新元素的可写指针
    auto* item1 = order.add_items();
    item1->set_sku("SKU-A");
    item1->set_qty(2);
    auto* item2 = order.add_items();
    item2->set_sku("SKU-B");
    item2->set_qty(5);

    // map：(*mutable_map())[k] = v 是固定写法；map 本质是 repeated entry
    (*order.mutable_labels())["channel"] = "web";
    (*order.mutable_labels())["region"] = "cn-east";

    // ── 序列化为二进制（生产链路） ──
    std::string wire;
    if (!order.SerializeToString(&wire)) {
        std::cerr << "serialize failed\n";
        return 1;
    }
    std::cout << "binary size: " << wire.size() << " bytes\n";

    // ── 反序列化回新对象，验证一致 ──
    basics::Order parsed;
    if (!parsed.ParseFromString(wire)) {
        std::cerr << "parse failed\n";
        return 1;
    }
    std::cout << "parsed id=" << parsed.id()
              << " items=" << parsed.items_size()
              << " labels=" << parsed.labels_size() << "\n";

    // ── JSON 互转（调试时打印 message 的最佳手段） ──
    std::string json;
    google::protobuf::util::JsonPrintOptions opts;
    opts.add_whitespace = true;
    (void)google::protobuf::util::MessageToJsonString(parsed, &json, opts);
    std::cout << "JSON:\n" << json;

    // ── optional 演示 ──
    basics::Profile p;
    std::cout << "默认 nickname has? " << p.has_nickname() << "\n";  // 0
    p.set_nickname("");  // 显式设成空串
    std::cout << "set空串后 has? " << p.has_nickname() << "\n";       // 1
    // age 是非 optional 标量，没 has_age()——proto3 的设计取舍

    // ── oneof：只能存一个，set 后另一个自动清空 ──
    basics::OperationResult r;
    r.set_success("done");
    std::cout << "result case before override: " << r.result_case() << "\n";  // 1=kSuccess
    r.set_error_msg("oops");
    std::cout << "result case after override:  " << r.result_case() << "\n";  // 2=kErrorMsg
    return 0;
}
