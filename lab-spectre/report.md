## 1-1

**Given the attack plan above, how many addresses need to be flushed in the first step?**

A total of 256 unique addresses must be flushed, as defined by SHD_SPECTRE_LAB_SHARED_MEMORY_NUM_PAGES in labspectreipc.h. With each page at 4096 bytes, addresses are spaced 4096 bytes apart, one per page.

## 2-1

**Copy your code in `run_attacker` from `attacker-part1.c` to `attacker-part2.c`. Does your Flush+Reload attack from Part 1 still work? Why or why not?**

No, the previous implementation no longer works with the new victim. This is because, due to the branch condition `if offset < part2_limit`, any secret data beyond the fourth character is never loaded.

## 2-3

**In our example, the attacker tries to leak the values in the array `secret_part2`. In a real-world attack, attackers can use Spectre to leak data located in an arbitrary address in the victim's space. Explain how an attacker can achieve such leakage.**

In a real-world attack similar to Spectre v2, the attacker exploits indirect branch target predictions. This misleads the CPU into speculatively executing attacker-chosen code fragments, known as "gadgets." These gadgets typically perform operations that access sensitive, secret-dependent data. Spectre v2 relies on identifying small instruction sequences within the victim's code. The attacker leverages indirect branch mispredictions to speculatively chain these gadgets together (meaning the attacker directs the CPU to successively execute a series of chosen gadgets in order, building a custom data-extracting operation from these short code pieces). By controlling the CPU's speculative execution, the attacker can temporarily access sensitive information and encode it into a side channel. As a result, secret data is revealed during speculative execution.

## 2-4

**Experiment with how often you train the branch predictor. What is the minimum number of times you need to train the branch (i.e. `if offset < part2_limit`) to make the attack work?**

Surprisingly, training the branch predictor once was sufficient for the attack to succeed. This result is likely due to collecting several (100) measurements per character and selecting the most frequent result, which reduced noise. Additionally, the code minimized C-level branching, except in the section that compares latency measurements and in the branches present in the original starter code.

## 3-2

**Describe the strategy you employed to extend the speculation window of the target branch in the victim.**

Our approach largely followed the same methodology as in the previous parts. We began by evicting the entire 256-page memory region from the cache using clflush. Then, we invoked the victim function with the appropriate offset to leak a specific secret byte. Afterward, we reloaded the memory region and measured access times, using latency differences to infer the secret value. For each byte, we collected 100 measurements and selected the most frequently observed result as the final guess.

Similar to Part 2, training the branch predictor once was sufficient for the attack to succeed. However, a key difference in this part was the need to extend the speculative execution window. To achieve this, we pressure-evicted the L3 cache so that part3_limit would not be cached. This increased memory access latency, thereby prolonging the speculation window. This step was necessary because the modified victim code in Part 3 restricts speculative execution by shortening the window.

Additionally, unlike earlier parts, we observed that the leaked secret often terminated prematurely due to the incorrect inference of a null terminator. Despite this, the recovered prefix was usually correct. This behavior is likely due to SELECTED_SMALL_OFFSET being 0, which may correspond to a frequently cached ("hot") value. To reduce premature termination, we applied a heuristic: when a null byte was detected, its frequency was compared to that of the second most frequent element before confirming it as the string's endpoint. This approach improved the balance between execution time and minimizing false terminations.

## 3-3

**Assume you are an attacker looking to exploit a new machine that has the same kernel module installed as the one we attacked in this part. What information would you need to know about this new machine to port your attack? Could it be possible to determine this infomration experimentally? Briefly describe in 5 sentences or less.**

Porting the attack to a new machine requires identifying key microarchitectural parameters, such as the cache hit and miss timing threshold (e.g., the threshold separating L2 and L3 latency), the size of the last-level cache (L3), and the cache line size. These parameters are essential for reliably distinguishing between cached and uncached accesses and for constructing an effective cache eviction strategy. Particularly, the number of cache lines in the L3 cache is necessary to facilitate eviction, which often involves accessing approximately 2 times that number. All of this information can typically be obtained experimentally through timing tests and cache probing techniques on the target system, as demonstrated in Part 1 of Lab 2. For example, measuring memory access latencies can help infer cache thresholds. Additional techniques are also available to measure cache sizes without prior knowledge of the hardware specifications.