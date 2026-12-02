/**
 **************************************************
 * @file        IST7400LibraryDataTypes.h
 * @brief       Header file defining custom data types used in IST7400
 *              library.
 *
 * @authors     Borna Biro for Soldered Engineering
 * @date        2025-08-27
 ***************************************************/

// Add a header guard.
#ifndef __IST7400_LIBRARY_DATA_TYPES_H__
#define __IST7400_LIBRARY_DATA_TYPES_H__

// Include standard C libraries.
#include "stdint.h"

// Define maximum IST7400 Output pins in parallel on one segment.
#define IST7400_LIBRARY_MAX_PARALLEL_OUTPUTS        4

// Define maximum segments per connector.
#define IST7400_LIBRARY_MAX_SEGMENTS_PER_OUTPUT     64

// Struct for the segment description.
typedef struct
{
    uint8_t pinsPerSegment;
    uint8_t chipId[IST7400_LIBRARY_MAX_PARALLEL_OUTPUTS];
    uint8_t pinList[IST7400_LIBRARY_MAX_PARALLEL_OUTPUTS];
}SegmentTypeDef;

// Struct for the connector look-up (pin mapping).
typedef struct
{
    uint8_t segmentsPerConnector;
    SegmentTypeDef segments[IST7400_LIBRARY_MAX_SEGMENTS_PER_OUTPUT];
}ConnectorTypeDef;

#endif
