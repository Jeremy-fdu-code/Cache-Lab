/* Cache Lab Bonus - 通过命中和未命中推断未知缓存的五个参数。 */
#include "solver.h"

/* 先读入 count 个相距 gap 字节的块，再按原顺序读一遍。
 * 只要发现一次未命中，就能确认这些块没能同时留在缓存中。
 */
static int all_fit(int count, uint32_t gap)
{
    cache_flush();

    for (int i = 0; i < count; ++i)
        cache_load((uint32_t)i * gap);

    for (int i = 0; i < count; ++i) {
        if (!cache_load((uint32_t)i * gap))
            return 0;
    }
    return 1;
}

/* X_i 表示地址 i * gap 所在的块。这里所有 X_i 都映射到同一组。 */
static int find_policy(int E, uint32_t gap)
{
    if (E == 1)
        return POLICY_LRU;  /* 只有一行，所有策略行为相同，题目不计此项。 */

    int previous = -1;
    for (int round = 0; round < 64; ++round) {
        cache_flush();
        for (int i = 0; i < E; ++i)
            cache_load((uint32_t)i * gap);  /* 按顺序装入 X_0 到 X_(E-1) */

        cache_load(0);                   /* 再用一次 X_0 */
        cache_load((uint32_t)E * gap);   /* 装入 X_E，迫使这一组淘汰一块 */

        int observed;
        if (!cache_load(0)) {
            observed = POLICY_FIFO;      /* X_0 被淘汰，本轮到此结束 */
        } else if (!cache_load(gap)) {
            observed = POLICY_LRU;       /* X_0 仍在，X_1 被淘汰 */
        } else {
            return POLICY_RANDOM;        /* X_0、X_1 都在，只可能淘汰了其他块 */
        }

        /* 随机策略也可能碰巧淘汰 X_0 或 X_1。重复同一实验，检查结果是否变化。 */
        if (round > 0 && observed != previous)
            return POLICY_RANDOM;
        previous = observed;
    }
    return previous;
}

void solve(void)
{
    /* 1. 模板中的探测。偏移 1、2、4、8……第一次未命中时恰好跨块。 */
    int b = 0;
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        ++b;
    uint32_t block_bytes = 1u << b;

    /* 2. 题目给出 s <= 9，组数一定整除 512。
     *    每次跨 512 个块，保证进入第 0 组，逐步试出每组有几行。
     */
    uint32_t gap = 512u * block_bytes;
    int E = 1;
    while (all_fit(E + 1, gap))
        ++E;

    /* 3. 固定 E + 1 个块，依次跨 1、2、4……个块。
     *    第一次放不下时，跨过的块数就等于组数。
     */
    int s = 0;
    while (all_fit(E + 1, block_bytes << s))
        ++s;

    /* 4. 从空缓存开始写地址 0，再读地址 0，读命中即为写分配。 */
    cache_flush();
    cache_store(0);
    int write_allocate = cache_load(0);

    /* 5. 区分替换策略。每个缓存只报告一次，参数顺序以 solver.h 为准。 */
    int policy = find_policy(E, gap);
    report(b, s, E, policy, write_allocate);
}
