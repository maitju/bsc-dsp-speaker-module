/*
 * link.c
 *
 *  Created on: 22 Oct 2026
 *      Author: maitj
 */


#include "link.h"
#include "usbd_cdc_if.h"
#include <string.h>
#define LINK_TIMEOUT_MS   200u
#define LINK_HDR_SIZE      16u
extern USBD_HandleTypeDef hUsbDeviceFS;
static uint8_t hdr[LINK_HDR_SIZE];     //CDC saadab taustal otse sellest puhvrist
static USBD_CDC_HandleTypeDef *Link_Cdc(void)
{
    if (hUsbDeviceFS.dev_state != USBD_STATE_CONFIGURED) {
        return NULL;
    }
    return (USBD_CDC_HandleTypeDef *)hUsbDeviceFS.pClassData;
}

// Ootab, kuni käimasolev saatmine lõpeb (TxState == 0), kuid mitte kauem kui LINK_TIMEOUT_MS.
static HAL_StatusTypeDef Link_WaitTx(void)
{
    uint32_t t0 = HAL_GetTick();
    USBD_CDC_HandleTypeDef *hcdc;

    while (1) {
        hcdc = Link_Cdc();
        if (hcdc == NULL) {
            return HAL_ERROR;
        }
        if (hcdc->TxState == 0u) {
            return HAL_OK;
        }
        if ((HAL_GetTick() - t0) > LINK_TIMEOUT_MS) {
            return HAL_TIMEOUT;
        }
    }
}

static HAL_StatusTypeDef Link_Send(const uint8_t *buf, uint16_t len)
{
    if (CDC_Transmit_FS((uint8_t *)buf, len) != USBD_OK) {
        return HAL_BUSY;
    }
    return Link_WaitTx();
}

HAL_StatusTypeDef Link_SendFrame(uint16_t type, uint16_t nfft, uint32_t navg,
                                 const float *data, uint32_t count)
{
    USBD_CDC_HandleTypeDef *hcdc  = Link_Cdc();
    uint32_t                bytes = count * 4u;
    HAL_StatusTypeDef       st;

    if (hcdc == NULL) {
        return HAL_ERROR;           //USB pole ühendatud.
    }
    if (hcdc->TxState != 0u) {
        return HAL_BUSY;            //Eelmine saatmine ei jõudnud kohale (Python ei kuula? Skipib
    }
    if (bytes > 0xFFFFu) {
        return HAL_ERROR;           //CDC_Transmit_FS on uint16t
    }

    memcpy(&hdr[0],  "DFST", 4); //DATAFRAME START
    memcpy(&hdr[4],  &type,  2);
    memcpy(&hdr[6],  &nfft,  2);
    memcpy(&hdr[8],  &navg,  4);
    memcpy(&hdr[12], &count, 4);

    st = Link_Send(hdr, LINK_HDR_SIZE);
    if (st != HAL_OK) {
        return st;
    }
    return Link_Send((const uint8_t *)data, (uint16_t)bytes);
}
