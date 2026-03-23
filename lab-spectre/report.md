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

Surprisingly, training the branch predictor once was sufficient for the attack to succeed. This result is likely due to collecting 100 measurements per character and selecting the most frequent result, which reduced noise. Additionally, the code minimized C-level branching, except in the section that compares latency measurements and in the branches present in the original starter code.

## 3-2

**Describe the strategy you employed to extend the speculation window of the target branch in the victim.**



## 3-3

**Assume you are an attacker looking to exploit a new machine that has the same kernel module installed as the one we attacked in this part. What information would you need to know about this new machine to port your attack? Could it be possible to determine this infomration experimentally? Briefly describe in 5 sentences or less.**


