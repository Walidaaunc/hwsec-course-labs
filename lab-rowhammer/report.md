## 1-2

**In a 64-bit system using 4KB pages, which bits are used to represent the page offset, and which are used to represent the page number?**

One kilobyte (KB) equals 1024 bytes (B). Therefore, 4 KB equals 4096 bytes. In a 64-bit system with 4KB pages, the **lower 12 bits represent the page offset**, since log_2(4096) = 12, while the **remaining 52 bits would constitute the page number**.

**How about for a 64-bit system using 2MB pages? Which bits are used for page number and which are for page offset?**

One megabyte (MB) is 1024 kilobytes (KB), or 1,048,576 bytes. Therefore, 2 MB equals 2,097,152 bytes. In a 64-bit system with 2 MB pages, the **lower 21 bits represent the page offset**, since log_2(2,097,152) = 21. The **remaining 43 bits represent the page number**.

**In a 2GB buffer, how many 2MB hugepages are there?**

One gigabyte (GB) equals 1,024 megabytes (MB). Thus, a 2 GB buffer contains **1,024 hugepages** of 2 MB each.

## 2-1

**Given a victim address 0x96ec3000, what is the value of its Row id? The value of its Column id?**

The hexadecimal value 0x96ec3000 is expressed in binary as 0b 1001 0110 1110 1100 0011 0000 0000 0000. In this representation, bits 17 to 31 correspond to the row ID, yielding **0b 1001 0110 1110 110** (or **0x4B76**), while bits 0 to 12 correspond to the column ID, resulting in **0b 1 0000 0000 0000** (or **0x1000**).

**For the same address, assume an arbitrary XOR function for computing the Bank id, list all possible attacker addresses whose Row id is one more than 0x96ec3000's Row id and all the other ids match, including the Bank id and Column id. Hint: there should be 16 such addresses total.**

The requirement that the attacker's row ID (bits 17 to 31) must be exactly one greater than the victim's row ID yields a row ID of 0b 1001 0110 1110 111 (or 0x4B77). The requirement that the column ID remains unchanged requires that bits 0 to 12 remain fixed. Under these constraints, only bits 13-16 are variable. These bits [13-16] represent the only independent degrees of freedom that do not affect the fixed row or column constraints, although they may influence the bank mapping. If the assumption is relaxed so that the unknown bank ID function, derived by XORing specific bits between 7 and 20, yields the same bank ID as the victim, then there are 16 possible addresses in the row immediately below the victim's address that share the same column ID and bank ID. These 16 addresses are as follows:

1) 0b 1001 0110 1110 111 **0 000** 1 0000 0000 0000 (0x96EE1000)
2) 0b 1001 0110 1110 111 **0 001** 1 0000 0000 0000 (0x96EE3000)
3) 0b 1001 0110 1110 111 **0 010** 1 0000 0000 0000 (0x96EE5000)
4) 0b 1001 0110 1110 111 **0 011** 1 0000 0000 0000 (0x96EE7000)
5) 0b 1001 0110 1110 111 **0 100** 1 0000 0000 0000 (0x96EE9000)
6) 0b 1001 0110 1110 111 **0 101** 1 0000 0000 0000 (0x96EEB000)
7) 0b 1001 0110 1110 111 **0 110** 1 0000 0000 0000 (0x96EED000)
8) 0b 1001 0110 1110 111 **0 111** 1 0000 0000 0000 (0x96EEF000)
9) 0b 1001 0110 1110 111 **1 000** 1 0000 0000 0000 (0x96EF1000)
10) 0b 1001 0110 1110 111 **1 001** 1 0000 0000 0000 (0x96EF3000)
11) 0b 1001 0110 1110 111 **1 010** 1 0000 0000 0000 (0x96EF5000)
12) 0b 1001 0110 1110 111 **1 011** 1 0000 0000 0000 (0x96EF7000)
13) 0b 1001 0110 1110 111 **1 100** 1 0000 0000 0000 (0x96EF9000)
14) 0b 1001 0110 1110 111 **1 101** 1 0000 0000 0000 (0x96EFB000)
15) 0b 1001 0110 1110 111 **1 110** 1 0000 0000 0000 (0x96EFD000)
16) 0b 1001 0110 1110 111 **1 111** 1 0000 0000 0000 (0x96EFF000)

## 2-3

**Analyze the statistics produced by your code when running part2, and report a threshold to distinguish the bank conflict.**

Increasing the sample size to 100,000 in part 2.cc produced a distinctly bimodal distribution. The primary cluster, spanning 316 to 344, corresponds to low-contention accesses. A second prominent cluster, observed between 488 and 500, reflects high-latency DRAM events such as bank conflicts or queueing delays. The intermediate region, from 348 to 376, contains negligible counts and serves as a separation zone between the two significant modes rather than representing a meaningful state. Given the clear separation between the two distributions, a decision boundary can be set at the midpoint between the upper limit of the normal cluster (344) and the lower limit of the high-latency cluster (488), yielding a threshold of **416**. This threshold effectively distinguishes the two observed modes with minimal overlap.

## 3-2

**Based on the XOR function you reverse-engineered, determine which of the 16 candidate addresses you derived in Discussion Question 2-1 maps to the same bank.**

Running part3.cc with the default ROUNDS value of 100 and a THRESHOLD value of 416 (as established in part 2) resulted in the program identifying function 0 as the correct one in all 10 trials.

Function 0 assigns each of the 16 candidate addresses identified in part 2 to a distinct memory bank. Notably, the candidate address **0b 1001 0110 1110 1110 0111 0000 0000 0000 (0x96EE7000)** is mapped to the same bank (bank 0110) as the victim address.

A Python script located in the part 3 directory verifies that each candidate address derived in part 2 maps to a unique bank when processed by function 0. The script also confirms that the candidate address 0x96EE7000 is mapped to the same bank as the victim address 0x96EC3000.

## 4-2

**Try different data pattern and include the bitflip observation statistics in the table below. Then answer the following questions:**

**Do your results match your expectations? What is the best pattern to trigger flips effectively?**

| Data Pattern (Victim/Aggressor) | 0x00/0xff | 0xff/0x00 | 0x00/0x00 | 0xff/0xff |
|:-------------------------------:|:---------:|:---------:|:---------:|:---------:|
|  Number of Flips (100 trials)   |    451    |    484    |     0     |    35     |

From the gathered results, it appears that striped data patterns (1-0-1 or 0-1-0) are most effective for triggering bitflips, whereas uniform patterns (1-1-1 and 0-0-0) are least effective. The 0-1-0 striped pattern yielded the highest aggregate number of bit flips (484) across 100 attempts. This observation aligns with the operational principles of DRAM, where capacitors represent binary data by storing or releasing electrical charge. A charged capacitor corresponds to a value of 1, representing a high state, while a discharged capacitor corresponds to a value of 0, representing a low state. The rowhammer effect arises when two wires are placed in proximity, and a change in current in one wire generates an electromagnetic field that induces a current in the neighboring wire through electromagnetic coupling. From intuition, we presume that depleting a charge is easier than charging it. This observation is supported by the results that, within uniform patterns, all high values (1-1-1) led to some bit flips (35 out of 100 attempts), whereas all low values (0-0-0) led to none.

## 5-1

**Given the ECC type descriptions listed above, fill in the following table (assuming a data length of 4). For detection/correction, answer "X" only if it can always detect/correct X number of errors, with no corner case exceptions. For detecting more than 1 error, the scheme is not required to tell exactly how many errors exist. We've filled in the first column for you.**

|                                    | 1-Repetition (No ECC) | 2-Repetition |  3-Repetition  | Single Parity | Bit Hamming(7,4) |
|:----------------------------------:|:---------------------:|:------------:|:--------------:|:-------------:|:----------------:|
| Code Rate (Data Bits / Total Bits) |      4 / 4 = 1.0      | 4 / 8 = 0.5  | 4 / 12 ≈ 0.333 |  4 / 5 = 0.8  |  4 / 7 ≈ 0.5714  |
|  Max Number of Errors Can Detect   |           0           |      1       |       2        |       1       |        2         |
|  Max Number of Errors Can Correct  |           0           |      0       |       1        |       0       |        1         |

## 5-3

**When a single bit flip is detected, describe how Hamming(22,16) can correct this error.**

In the case of a single-bit flip in Hamming(22,16), the system computes the syndrome by XORing the extracted parity bits (P0-P4) with the reconstructed parity bits derived from the data bits (D0-D15). A non-zero syndrome identifies the position of the flipped bit. The overall parity is subsequently computed by XORing all 22 bits; a result of 1 confirms the presence of a single-bit error. The system corrects the error by flipping the bit at the position indicated by the syndrome.

However, if the syndrome is 0 and the overall parity bit is 1, this indicates an error in the overall parity bit (P5), which can be corrected by toggling P5. In all other configurations of the syndrome and parity, the error cannot be corrected, or the data may already be correct.

## 5-5

**Can the Hamming(22,16) code we implemented always protect us from rowhammer attacks? If not, describe how a clever attacker could work around this scheme.**

A Rowhammer attack involves repeatedly accessing specific rows of memory, which causes neighboring rows to experience bit flips due to the inherent physical properties of DRAM cells. Frequent access to a single memory cell can cause charge leakage from the capacitors of neighboring cells, leading to multiple bit flips. Although the Hamming(22,16) code can correct a single bit flip and detect up to two bit flips, it is ineffective when multiple bits are flipped. When a Rowhammer attack induces more than two bit flips in a memory region, the Hamming code cannot reliably detect or correct the resulting errors.

For instance, if an attacker induces multiple bit flips, including both data and parity bits, the Hamming(22,16) can become overwhelmed, leading to silent data corruption, uncorrectable errors, or incorrect error correction. An attacker could exploit this vulnerability by intentionally causing multiple bit flips in adjacent memory cells before the DRAM refresh period.