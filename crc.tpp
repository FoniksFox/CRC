#ifndef CRC_TPP
#define CRC_TPP

namespace crc {

    namespace detail {
        constexpr auto generate_reflect8_table() noexcept -> std::array<uint8_t, 256> {
            std::array<uint8_t, 256> table = {};
            
            for (size_t i = 0; i < 256; ++i) {
                uint8_t reflected = 0;
                for (size_t j = 0; j < 8; ++j) {
                    if (i & (1 << j)) {
                        reflected |= (1 << (7 - j));
                    }
                }
                table[i] = reflected;
            }

            return table;
        }

        constexpr auto reflect8_table = generate_reflect8_table();

        template<size_t width>
        constexpr auto reflect(crc_result_t<width> value) noexcept -> crc_result_t<width> {
            crc_result_t<width> reflected = 0;
            for (size_t i = 0; i < width; ++i) {
                if (value & (1ULL << i)) {
                    reflected |= (1ULL << (width - 1 - i));
                }
            }
            return reflected;
        }

        template<CrcPolicy Policy>
        constexpr auto generate_crc_table() noexcept -> std::array<crc_result_t<Policy::width>, 256> {
            std::array<crc_result_t<Policy::width>, 256> table = {};

            for (size_t i = 0; i < 256; ++i) {
                crc_result_t<Policy::width> crc = static_cast<crc_result_t<Policy::width>>(i) << (Policy::width - 8);
                for (int j = 0; j < 8; ++j) {
                    crc = (crc << 1) ^ ((static_cast<std::make_signed_t<decltype(crc)>>(crc) >> (Policy::width - 1)) & Policy::poly);
                }
                table[i] = crc;
            }

            return table;
        }

        template<CrcPolicy Policy>
        inline constexpr auto crc_table = generate_crc_table<Policy>();
    }

    template<CrcPolicy Policy>
    constexpr auto compute(const uint8_t* data, size_t length) noexcept -> crc_result_t<Policy::width> {
        auto adapted_data = std::span{data, length} 
        | std::views::transform([](uint8_t byte) { // Reflect input byte if needed
            return Policy::ref_in ? detail::reflect8_table[byte] : byte;
        });
        crc_result_t<Policy::width> crc = std::ranges::fold_left(adapted_data, Policy::init, [](auto crc, uint8_t byte) { // Main CRC calculation loop with starting value, could be optimized for different polynomial specializations
            // Process each byte, could be optimized to process word-sized chunks for performance
            uint8_t table_index = static_cast<uint8_t>((crc >> (Policy::width - 8)) ^ byte);
            crc = (crc << 8) ^ detail::crc_table<Policy>[table_index];
            crc &= detail::width_mask<Policy::width>;
            return crc;
        });

        if constexpr (Policy::ref_out) {
            crc = detail::reflect<Policy::width>(crc);
        }

        if constexpr (Policy::xor_out != 0) {
            crc ^= Policy::xor_out;
        }

        return crc;
    }

    template<CrcPolicy Policy, std::ranges::contiguous_range R>
    inline constexpr auto compute(const R& data) noexcept -> crc_result_t<Policy::width> {
        return compute<Policy>(std::ranges::data(data), std::ranges::size(data));
    }

    template<CrcPolicy Policy>
    constexpr auto check(const uint8_t* data, size_t length) noexcept -> bool { // Implementation in progress
        const size_t data_length = length - sizeof(crc_result_t<Policy::width>);
        const uint8_t* crc_bytes = data + data_length;

        crc_result_t<Policy::width> received_crc = 0;
        for (size_t i = 0; i < sizeof(crc_result_t<Policy::width>); ++i) {
            received_crc = (received_crc << 8) | crc_bytes[i];
        }

        return compute<Policy>(data, data_length) == received_crc;
    }

    template<CrcPolicy Policy, std::ranges::contiguous_range R>
    inline constexpr auto check(const R& data) noexcept -> bool {
        return check<Policy>(std::ranges::data(data), std::ranges::size(data));
    }

}

#endif // CRC_TPP