// ═══════════════════════════════════════════════════════════════════
// 跳表测试
//   1. 基本插入与查询
//   2. 更新已有 key
//   3. 有序遍历（验证跳表的有序性）
//   4. size / level
//   5. 与 std::map 的性能对比
// ═══════════════════════════════════════════════════════════════════
#include <algorithm>
#include <chrono>
#include <cstddef>
#include <iostream>
#include <map>
#include <numeric>
#include <random>
#include <string>
#include <vector>

#include "skiplist.h"

int main() {
    std::cout << "══════ 测试 1：基本插入与查询 ══════\n";
    {
        SkipList<std::string, int> sl;
        sl.put("banana", 2);
        sl.put("apple", 1);
        sl.put("cherry", 3);
        sl.put("date", 4);

        std::cout << "size = " << sl.size() << "   level = " << sl.level() << "\n";

        // 存在的 key：期望查到且值相等
        auto check_found = [&](const char* k, int expected) {
            const int* v = sl.get(k);
            std::cout << "  get(\"" << k << "\") = "
                      << (v ? std::to_string(*v) : "nullptr")
                      << ((v != nullptr && *v == expected) ? "   ✓" : "   ✗") << "\n";
        };
        // 不存在的 key：期望返回 nullptr
        auto check_missing = [&](const char* k) {
            const int* v = sl.get(k);
            std::cout << "  get(\"" << k << "\") = "
                      << (v ? std::to_string(*v) : "nullptr")
                      << ((v == nullptr) ? "   ✓（不存在，符合预期）" : "   ✗ 不该存在")
                      << "\n";
        };

        check_found("apple", 1);
        check_found("banana", 2);
        check_found("cherry", 3);
        check_found("date", 4);
        check_missing("eggplant");

        std::cout << "  contains(\"apple\") = "
                  << (sl.contains("apple") ? "true" : "false") << "\n";
    }

    std::cout << "\n══════ 测试 2：更新已有 key ══════\n";
    {
        SkipList<std::string, int> sl;
        sl.put("a", 1);
        sl.put("b", 2);
        sl.put("a", 999);              // 更新，不是新增
        std::cout << "size = " << sl.size() << "   ← 应该是 2\n";
        std::cout << "a = " << *sl.get("a") << "   ← 应该是 999\n";
        std::cout << "b = " << *sl.get("b") << "\n";
    }

    std::cout << "\n══════ 测试 3：有序遍历 ══════\n";
    {
        SkipList<int, int> sl;
        for (int k : {50, 20, 80, 10, 30, 70, 90, 40, 60}) sl.put(k, k * 10);

        std::cout << "遍历结果: ";
        std::vector<int> keys;
        sl.for_each([&keys](const int& k, const int& /*v*/) { keys.push_back(k); });
        for (int k : keys) std::cout << k << " ";
        std::cout << "\n";

        bool sorted = std::is_sorted(keys.begin(), keys.end());
        std::cout << "是否严格递增: " << (sorted ? "✓ 是" : "✗ 否") << "\n";
        std::cout << "遍历次数 = " << keys.size() << "，size = " << sl.size() << "\n";
    }

    std::cout << "\n══════ 测试 4：大数据量（5 万条）══════\n";
    {
        constexpr int N = 50000;

        std::vector<int> keys(N);
        std::iota(keys.begin(), keys.end(), 1);
        std::mt19937 rng(2026);
        std::shuffle(keys.begin(), keys.end(), rng);

        SkipList<int, int> sl;
        for (int k : keys) sl.put(k, k * 2);

        std::cout << "size = " << sl.size() << "   level = " << sl.level() << "\n";
        std::cout << "理论上层数 ≈ log2(" << N << ") = "
                  << static_cast<int>(std::log2(static_cast<double>(N))) << "\n";

        int ok = 0;
        for (int k : keys) {
            const int* v = sl.get(k);
            if (v != nullptr && *v == k * 2) ++ok;
        }
        std::cout << "全部可查: " << ok << " / " << N << "\n";

        // 顺序遍历校验
        long long prev = 0;
        bool sorted = true;
        sl.for_each([&](const int& k, const int&) {
            if (k <= prev) sorted = false;
            prev = k;
        });
        std::cout << "遍历有序: " << (sorted ? "✓ 是" : "✗ 否") << "\n";
    }

    std::cout << "\n══════ 测试 5：与 std::map 的性能对比 ══════\n";
    {
        constexpr int N = 100000;
        std::vector<int> keys(N);
        std::iota(keys.begin(), keys.end(), 1);
        std::mt19937 rng(7);
        std::shuffle(keys.begin(), keys.end(), rng);

        using Clock = std::chrono::steady_clock;

        // ── 跳表 ──
        SkipList<int, int> sl;
        auto t0 = Clock::now();
        for (int k : keys) sl.put(k, k);
        auto t1 = Clock::now();
        long long sink = 0;
        for (int k : keys) {
            if (const int* v = sl.get(k)) sink += *v;
        }
        auto t2 = Clock::now();

        // ── std::map（红黑树）──
        std::map<int, int> mp;
        auto t3 = Clock::now();
        for (int k : keys) mp[k] = k;
        auto t4 = Clock::now();
        for (int k : keys) {
            auto it = mp.find(k);
            if (it != mp.end()) sink += it->second;
        }
        auto t5 = Clock::now();

        auto ms = [](Clock::time_point a, Clock::time_point b) {
            return std::chrono::duration<double, std::milli>(b - a).count();
        };

        std::cout << "插入 " << N << " 条\n";
        std::cout << "  跳表    : " << ms(t0, t1) << " ms\n";
        std::cout << "  std::map: " << ms(t3, t4) << " ms\n";
        std::cout << "查找 " << N << " 次\n";
        std::cout << "  跳表    : " << ms(t1, t2) << " ms\n";
        std::cout << "  std::map: " << ms(t4, t5) << " ms\n";
        std::cout << "（跳表通常插入更快，查找接近；主要优势是实现简单 + 易并发）\n";
        std::cout << "校验和 = " << sink << "\n";
    }

    std::cout << "\n全部测试完成\n";
    return 0;
}
