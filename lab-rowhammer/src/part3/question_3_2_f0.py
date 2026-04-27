victim_address = "0b 1001 0110 1110 1100 0011 0000 0000 0000"

# The candidate addresses generated in Discussion Question 2-1
candidate_addresses = [
    "0b 1001 0110 1110 1110 0001 0000 0000 0000",
    "0b 1001 0110 1110 1110 0011 0000 0000 0000",
    "0b 1001 0110 1110 1110 0101 0000 0000 0000",
    "0b 1001 0110 1110 1110 0111 0000 0000 0000",
    "0b 1001 0110 1110 1110 1001 0000 0000 0000",
    "0b 1001 0110 1110 1110 1011 0000 0000 0000",
    "0b 1001 0110 1110 1110 1101 0000 0000 0000",
    "0b 1001 0110 1110 1110 1111 0000 0000 0000",
    "0b 1001 0110 1110 1111 0001 0000 0000 0000",
    "0b 1001 0110 1110 1111 0011 0000 0000 0000",
    "0b 1001 0110 1110 1111 0101 0000 0000 0000",
    "0b 1001 0110 1110 1111 0111 0000 0000 0000",
    "0b 1001 0110 1110 1111 1001 0000 0000 0000",
    "0b 1001 0110 1110 1111 1011 0000 0000 0000",
    "0b 1001 0110 1110 1111 1101 0000 0000 0000",
    "0b 1001 0110 1110 1111 1111 0000 0000 0000"
]

# Stores addresses grouped by their computed bank (4-bit key)
banks = {}

# Implements function 0
def run_f0(address):
    # Removes spaces and the "0b" prefix, then converts address to an integer
    binary = int(address.replace(" ", "").replace("0b", ""), 2)

    # Inner helper function to extract the n-th bit
    def b(n):   # (e.g., LSB = b(0))
        return (binary >> n) & 1

    # Computes the output bits using XOR combinations of the address bits
    bit_0 = b(14) ^ b(17)
    bit_1 = b(15) ^ b(18)
    bit_2 = b(16) ^ b(19)

    # Computes the final bit as a parity over selected bits
    bit_3 = 0
    for i in [7, 8, 9, 12, 13, 15, 16]:
        bit_3 ^= b(i)

    # Constructs the 4-bit bank key as a string
    key = f"{bit_0}{bit_1}{bit_2}{bit_3}"

    # Appends the address to the corresponding bank group
    banks.setdefault(key, []).append(address)

if __name__ == "__main__":
    run_f0(victim_address)

    for candidate_address in candidate_addresses:
        run_f0(candidate_address)

    for bank, addresses in sorted(banks.items()):
        print(f"Bank: {bank}, Addresses: {addresses}")