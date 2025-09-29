// CRC Library

#ifndef CRC_HPP
#define CRC_HPP

#include <cstdint>     // for uint8_t, uint64_t
#include <cstddef>     // for size_t
#include <type_traits> // for std::convertible_to
#include <concepts>
#include <ranges>    // for modern C++ containers
#include <algorithm> // for fold_left
#include <span>
#include <array>

namespace crc {
    /**
     * @brief Type alias for CRC result based on width.
     * 
     * This alias resolves to the smallest unsigned integer type that can hold the specified width.
     * 
     * @tparam Width The width of the CRC in bits.
     */
    template <size_t Width>
    using crc_result_t = std::conditional_t<Width <= 8, uint8_t,
                                            std::conditional_t<Width <= 16, uint16_t,
                                                            std::conditional_t<Width <= 32, uint32_t, uint64_t>>>;

    /**
     * @brief Concept defining the requirements for a CRC policy.
     * 
     * A CRC policy must provide the following static members:
     * 
     * - width: The width of the CRC in bits.
     * 
     * - poly: The polynomial used for the CRC calculation, first bit is implicitly assumed to be 1, last bit must be 1.
     * 
     * - init: The initial value for the CRC calculation.
     * 
     * - xor_out: The value to XOR with the final CRC result.
     * 
     * - ref_in: Whether to reflect input bytes.
     * 
     * - ref_out: Whether to reflect the final CRC result.
     * 
     * @tparam T The type to check.
     */
    template<typename T>
    concept CrcPolicy = requires {
        { T::width } -> std::convertible_to<size_t>;
        { T::poly } -> std::convertible_to<crc_result_t<T::width>>;
        { T::init } -> std::convertible_to<crc_result_t<T::width>>;
        { T::xor_out } -> std::convertible_to<crc_result_t<T::width>>;
        { T::ref_in } -> std::convertible_to<bool>;
        { T::ref_out } -> std::convertible_to<bool>;
        
        // Ensure width is reasonable
        requires T::width >= 8 && T::width <= 64;
        
        // Polynomial validation: must be odd (lowest bit set for maximum period)
        requires (T::poly & 1ULL) != 0;
    };

    /**
     * @brief Computes the CRC for the given data using the specified policy, may use lookup table.
     *
     * @param Policy The CRC policy to use.
     * @param data Pointer to the input data.
     * @param length Length of the input data.
     *
     * @return The computed CRC value.
     *
     * @example
     * const uint8_t data[] = {0x01, 0x02, 0x03, 0x04};
     * auto crc = compute<policies::CRC32>(data, sizeof(data));
     * // crc contains the CRC-32 checksum as uint32_t
     */
    template <CrcPolicy Policy>
    constexpr auto compute(const uint8_t *data, size_t length) noexcept -> crc_result_t<Policy::width>;

    /**
     * @brief Computes the CRC for the given data using the specified policy, may use lookup table.
     *
     * @param Policy The CRC policy to use.
     * @param data The input data as a contiguous range (e.g., std::vector, std::array).
     *
     * @return The computed CRC value.
     *
     * @example
     * std::vector<uint8_t> data = {0x01, 0x02, 0x03, 0x04};
     * auto crc = compute<policies::CRC16_CCITT>(data);
     * // crc contains the CRC-16 checksum as uint16_t
     */
    template <CrcPolicy Policy, std::ranges::contiguous_range R>
    inline constexpr auto compute(const R &data) noexcept -> crc_result_t<Policy::width>;

    /**
     * @brief Verifies the CRC for the given data using the specified policy, may check with lookup table.
     *
     * @param Policy The CRC policy to use.
     * @param data Pointer to the input data.
     * @param length Length of the input data (including CRC).
     *
     * @return true if CRC is valid, false otherwise.
     *
     * @example
     * const uint8_t packet[] = {0x01, 0x02, 0x03, 0x04, 0xAB, 0xCD, 0xEF, 0x12}; // data + CRC
     * bool is_valid = check<policies::CRC32>(packet, sizeof(packet));
     */
    template <CrcPolicy Policy>
    constexpr auto check(const uint8_t *data, size_t length) noexcept -> bool;

    /**
     * @brief Verifies the CRC for the given data using the specified policy, may check with lookup table.
     *
     * @param Policy The CRC policy to use.
     * @param data The input data as a contiguous range (e.g., std::vector, std::array).
     */
    template <CrcPolicy Policy, std::ranges::contiguous_range R>
    inline constexpr auto check(const R &data) noexcept -> bool;

    namespace policies
    {
        /**
         * @brief CRC-32 (Ethernet, ZIP, etc.) policy.
         */
        struct CRC32
        {
            static constexpr size_t width = 32;
            static constexpr uint32_t poly = 0x04C11DB7;
            static constexpr uint32_t init = 0xFFFFFFFF;
            static constexpr uint32_t xor_out = 0xFFFFFFFF;
            static constexpr bool ref_in = true;
            static constexpr bool ref_out = true;
        };

        /**
         * @brief CRC-16-CCITT (XModem) policy.
         */
        struct CRC16_CCITT
        {
            static constexpr size_t width = 16;
            static constexpr uint16_t poly = 0x1021;
            static constexpr uint16_t init = 0xFFFF;
            static constexpr uint16_t xor_out = 0x0000;
            static constexpr bool ref_in = false;
            static constexpr bool ref_out = false;
        };
    }

    namespace detail
    {
        /**
         * @brief Reflects the lower 'width' bits of 'value'.
         */
        template <size_t width> // Add missing template parameter!
        constexpr auto reflect(crc_result_t<width> value) noexcept -> crc_result_t<width>;

        /**
         * @brief Mask to ensure CRC values fit within the specified width.
         */
        template<size_t width>
        inline constexpr crc_result_t<width> width_mask = 
            width >= sizeof(crc_result_t<width>) * 8 ? ~static_cast<crc_result_t<width>>(0) : 
            (static_cast<crc_result_t<width>>(1) << width) - 1;

        /**
         * @brief Generates a table for reflecting 8-bit values.
         */
        constexpr auto generate_reflect8_table() noexcept -> std::array<uint8_t, 256>; // Add return type

        /**
         * @brief Generates the CRC lookup table based on the given policy.
         */
        template <CrcPolicy Policy>
        constexpr auto generate_crc_table() noexcept -> std::array<crc_result_t<Policy::width>, 256>; // Add return type
    }

}

#include "crc.tpp"

#endif // CRC_HPP