#include "include/domain/dwi_drop.h"

int16_t dwi_drop_y(uint32_t elapsed_ms) {
    if (elapsed_ms >= DWI_DROP_MS) {
        return DWI_DROP_TO_Y;
    }
    uint32_t travelled = (DWI_DROP_TO_Y - DWI_DROP_FROM_Y) * elapsed_ms * elapsed_ms /
                         ((uint32_t)DWI_DROP_MS * DWI_DROP_MS);
    return (int16_t)(DWI_DROP_FROM_Y + (int32_t)travelled);
}
