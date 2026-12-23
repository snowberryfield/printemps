/*****************************************************************************/
// Copyright (c) 2020-2026 Yuji KOGUMA
// Released under the MIT license
// https://opensource.org/licenses/mit-license.php
/*****************************************************************************/
#ifndef PRINTEMPS_MIP_MPS_MPS_BOUND_TYPE_H__
#define PRINTEMPS_MIP_MPS_MPS_BOUND_TYPE_H__

namespace printemps::mip::mps {
/*****************************************************************************/
enum class MPSBoundType : uint8_t {
    BV,
    FR,
    MI,
    PL,
    LO,
    LI,
    UP,
    UI,
    FX,
    UNKNOWN
};

/*****************************************************************************/
inline MPSBoundType bound_type_map(
    const std::string_view& a_STYPE_SV) noexcept {
    switch (a_STYPE_SV.size()) {
        case 2: {
            const char C0 = a_STYPE_SV[0];
            const char C1 = a_STYPE_SV[1];
            if (C0 == 'B' && C1 == 'V') {
                return MPSBoundType::BV;
            }
            if (C0 == 'F' && C1 == 'R') {
                return MPSBoundType::FR;
            }
            if (C0 == 'M' && C1 == 'I') {
                return MPSBoundType::MI;
            }
            if (C0 == 'P' && C1 == 'L') {
                return MPSBoundType::PL;
            }
            if (C0 == 'L' && C1 == 'O') {
                return MPSBoundType::LO;
            }
            if (C0 == 'L' && C1 == 'I') {
                return MPSBoundType::LI;
            }
            if (C0 == 'U' && C1 == 'P') {
                return MPSBoundType::UP;
            }
            if (C0 == 'U' && C1 == 'I') {
                return MPSBoundType::UI;
            }
            if (C0 == 'F' && C1 == 'X') {
                return MPSBoundType::FX;
            }
            break;
        }
        default:
            break;
    }
    return MPSBoundType::UNKNOWN;
}
}  // namespace printemps::mip::mps
#endif
/*****************************************************************************/
// END
/*****************************************************************************/
