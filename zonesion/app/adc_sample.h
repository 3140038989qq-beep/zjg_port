#ifndef __ADC_SAMPLE_H_
#define __ADC_SAMPLE_H_

#include <stdint.h>

#define ADC_DEV_NAME        "adc1"      // ADC设备名称
#define AIR_ADC_CHANNEL     14          // 空气质量传感器ADC通道
#define GAS_ADC_CHANNEL     10          // 烟雾传感器ADC通道

int adc_open(void);
int adc_getVal(uint8_t channel);
int adc_close(void);


#endif // __ADC_SAMPLE_H_
