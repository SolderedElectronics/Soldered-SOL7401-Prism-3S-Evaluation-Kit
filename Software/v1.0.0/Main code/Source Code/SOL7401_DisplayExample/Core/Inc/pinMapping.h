/**
 **************************************************
 * @file        pinMapping.h
 * @brief       Header file defining exact pin mapping
 *              of the segments, connectors outputs and
 *              IST7400 output pins.
 *
 * @authors     Borna Biro for Soldered Engineering
 * @date        2025-08-28
 ***************************************************/

// Add header guard.
#ifndef __IST7400_PIN_MAPPING_H__
#define __IST7400_PIN_MAPPING_H__

#include "IST7400LibraryDataTypes.h"

#define NUM_OF_SEGMENTS 	  64
#define NUM_OF_PARALLEL_LINES 4
#define NUM_OF_CONNECTORS     1

/**
 * @brief   Pin definition of the connectors.
 * 
 *          The following code maps out the pin configuration between the connected panel and IST7401 outputs.
 *          The array starts from IST1-SEG15 ... IST1-SEG0 to IST4-SEG13 ... IST4-SEG0 as per the SOL7401
 *          datasheet, page 11.
 * 
 *          Each segment has 3 values:
 *          1. Number of parallel lines - how many lines are connected from the IST7401 driver to a single
 *             segment on the panel.
 *          2. An array which is used to select which of the available IST drivers is connected to that
 *             specific segment (by their CS pin, goes from 0 to 3).
 *          3. An array of pins that are connected from the IST to the panel.
 * 
 *          The mentioned pin configurations between the IST7401 drivers and panel are described in the
 *          SOL7401 datasheet, pages 6-9.
 */
extern ConnectorTypeDef pinMappingDefine[NUM_OF_CONNECTORS];

#endif
