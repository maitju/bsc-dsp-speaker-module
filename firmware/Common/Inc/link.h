/*
 * link.h
 *
 *  Created on: 22 Oct 2026
 *      Author: maitj
 */

#ifndef INC_LINK_H_
#define INC_LINK_H_

#define LINK_T_BANDS 4u
#define LINK_T_SPECTRA   1
#define LINK_T_RAW      10
#define LINK_T_FILTERS 5u
#include <stdint.h>
#include "main.h"
HAL_StatusTypeDef Link_SendFrame(uint16_t type, uint16_t nfft, uint32_t navg,
                                 const float *data, uint32_t count);
#endif /* INC_LINK_H_ */
