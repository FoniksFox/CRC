#include "crc.hpp"
#include <iostream>
#include <vector>

constexpr uint8_t data[] = {0x31, 0x32, 0x33, 0x34, 0x35}; // ASCII for "12345"
constexpr auto crc32 = crc::compute<crc::policies::CRC32>(data, sizeof(data));
constexpr auto crc16 = crc::compute<crc::policies::CRC16_CCITT>(data, sizeof(data));
constexpr uint8_t data_with_crc[] = {0x31, 0x32, 0x33, 0x34, 0x35, 
                             static_cast<uint8_t>(crc32 >> 24), 
                             static_cast<uint8_t>(crc32 >> 16), 
                             static_cast<uint8_t>(crc32 >> 8), 
                             static_cast<uint8_t>(crc32)};
constexpr bool is_crc32_valid = crc::check<crc::policies::CRC32>(data_with_crc, sizeof(data_with_crc));

int main() {
    std::cout << "CRC-32: " << std::hex << crc32 << std::dec << std::endl;

    std::vector<uint8_t> data_vec = {0x31, 0x32, 0x33, 0x34, 0x35}; // ASCII for "12345"
    
    std::cout << "CRC-16-CCITT: " << std::hex << crc16 << std::dec << std::endl;

    std::cout << "CRC-32 valid: " << (is_crc32_valid ? "true" : "false") << std::endl;

    return 0;
}