#pragma once

// ═══════════════════════════════════════════════════════════════════
// SkipList —— 跳表
//
// 用于 LSM 的 MemTable：内存中的【有序】键值表。
//
// 结构（每个节点有多个层的 forward 指针）：
//
//   Level 2:  head ──────────────────────→ [50]
//   Level 1:  head ──────────→ [20] ─────→ [50]
//   Level 0:  head → [1] → [5] → [10] → [20] → [30] → [50]
//
// 查找：从最高层开始，能往右就往右，不能就往下一层 → 平均 O(log n)
//
// 【为什么 MemTable 用跳表而不用红黑树】
//   1. 实现简单：没有旋转，插入只需改指针
//   2. 并发友好：插入只影响局部的前驱指针，容易做无锁（RocksDB 就是这么做的）
//   3. 范围查询好：底层链表本身就是有序的，顺序遍历成本极低
//      （红黑树做范围查询要中序遍历，且难以并发）
// ═══════════════════════════════════════════════════════════════════

#include <cstddef>
#include <random>
#include <vector>

template <typename Key, typename Value>
class SkipList {
public:
    explicit SkipList(int max_level = 16, unsigned seed = 42)
        : max_level_(max_level), rng_(seed) {
        head_ = new Node(Key{}, Value{}, max_level);
        current_level_ = 1;
    }

    ~SkipList() {
        // 从第 0 层（最底层，包含所有节点）开始逐个释放
        Node* cur = head_->next[0];
        while (cur != nullptr) {
            Node* next = cur->next[0];
            delete cur;
            cur = next;
        }
        delete head_;
    }

    SkipList(const SkipList&)            = delete;
    SkipList& operator=(const SkipList&) = delete;

    std::size_t size() const  { return size_; }
    int         level() const { return current_level_; }   // 当前最高层

    // ───────────────────────────────────────────────────────────
    // ★★★ 任务 1：put —— 插入或更新 ★★★
    //
    //  ① std::vector<Node*> prev;
    //     Node* found = find_greater_or_equal(key, &prev);
    //
    //  ② 如果 found 存在且 found->key == key：
    //         found->value = value;
    //         return;                      ← 更新，size_ 不变
    //
    //  ③ 否则插入新节点：
    //     int lv = random_level();
    //
    //     // 如果新节点的层数超过当前最高层，多出来的高层的 prev 都是 head_
    //     if (lv > current_level_) {
    //         for (int i = current_level_; i < lv; ++i) prev[i] = head_;
    //         current_level_ = lv;
    //     }
    //
    //     Node* node = new Node(key, value, lv);
    //     for (int i = 0; i < lv; ++i) {
    //         node->next[i] = prev[i]->next[i];   // 先接上后面的
    //         prev[i]->next[i] = node;            // 再让前面指向自己
    //     }
    //     ++size_;
    //
    //  ⚠️ 两个指针赋值的顺序不能反！
    //     先 node->next[i] = prev[i]->next[i]，再改 prev[i]->next[i]。
    //     反了的话，prev[i]->next[i] 已经被改成 node，node->next 就成了自己 → 死循环。
    // ───────────────────────────────────────────────────────────
    void put(const Key& key, const Value& value) {
        // TODO
      std::vector<Node*> prev;
      Node* found=find_greater_or_equal(key,&prev);
      if(found!=nullptr&&found->key==key){
        found->value=value;
        return;
      }
      else{
        int lv=random_level();
        if(lv>current_level_){
            for(int i=current_level_;i<lv;i++){
                prev[i]=head_;
            }
            current_level_=lv;
        }
        Node* node=new Node(key,value,lv);
        for(int i=0;i<lv;i++){
            node->next[i]=prev[i]->next[i];
            prev[i]->next[i]=node;
        }
        ++size_;
      }
    }

    // ───────────────────────────────────────────────────────────
    // ★★★ 任务 2：get —— 查找 ★★★
    //
    //  ① Node* found = find_greater_or_equal(key, nullptr);
    //  ② found 存在且 found->key == key → return &found->value
    //  ③ 否则 return nullptr
    // ───────────────────────────────────────────────────────────
    const Value* get(const Key& key) const {
        // TODO
        Node* found=find_greater_or_equal(key,nullptr);
        if(found&&found->key==key){
            return &(found->value);
        }
        return nullptr;
    }

    bool contains(const Key& key) const { return get(key) != nullptr; }

    // ── 有序遍历（第 0 层链表本身就是有序的）──
    //   flush 到 SSTable 时就用它，保证写出的文件是有序的
    template <typename Fn>
    void for_each(Fn&& fn) const {
        for (const Node* p = head_->next[0]; p != nullptr; p = p->next[0]) {
            fn(p->key, p->value);
        }
    }

private:
    struct Node {
        Key                key;
        Value              value;
        std::vector<Node*> next;   // next[i] = 第 i 层的后继（nullptr = 该层到此结束）

        Node(const Key& k, const Value& v, int lv)
            : key(k), value(v), next(static_cast<std::size_t>(lv), nullptr) {}
    };

    // 每层以 1/2 的概率晋升 → 期望层数 = 2，最高层期望约 log₂(n)
    int random_level() {
        int lv = 1;
        while (lv < max_level_ && (rng_() & 1u) != 0u) {
            ++lv;
        }
        return lv;
    }

    // ── 核心辅助函数（已给出，你需要读懂它）──
    //
    // 从最高层往下，一层一层往右走，直到该层下一个节点的 key >= 目标 key。
    // 返回第 0 层上【第一个 key >= 目标】的节点。
    // 如果传了 prev，则 prev[i] = 第 i 层上"最后一个 key < 目标"的节点
    //                        （也就是第 i 层插入位置的前驱）
   Node* find_greater_or_equal(const Key& key, std::vector<Node*>* prev) const {
    Node* cur = head_;

    // ★ 关键改动：只有传了 prev 才准备它
    if (prev != nullptr) {
        prev->assign(static_cast<std::size_t>(max_level_), nullptr);
    }

    for (int i = max_level_ - 1; i >= 0; --i) {
        while (cur->next[i] != nullptr && cur->next[i]->key < key) {
            cur = cur->next[i];
        }
        if (prev != nullptr) {
            (*prev)[static_cast<std::size_t>(i)] = cur;
        }
    }
    return cur->next[0];
}

    Node*       head_;          // 哨兵头节点，本身不存有效数据
    int         max_level_;
    int         current_level_; // 当前实际用到的最高层
    std::size_t size_ = 0;
    std::mt19937 rng_;
};
