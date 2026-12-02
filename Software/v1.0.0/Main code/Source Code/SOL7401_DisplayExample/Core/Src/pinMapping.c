/**
 **************************************************
 * @file        pinMapping.c
 * @brief       Source file defining exact pin mapping
 *              of the segments, connectors outputs and
 *              IST7400 output pins.
 *
 * @authors     Borna Biro for Soldered Engineering
 * @date        2025-08-28
 ***************************************************/

#include "pinMapping.h"

ConnectorTypeDef pinMappingDefine[NUM_OF_CONNECTORS] =
{
        // Connector K0
        {NUM_OF_SEGMENTS,
                {
                	//--- IST0 Segment mapping ---
                        {
                            // Segment15 / Output15
                            4,
                            {0, 0, 0, 0},
                            {60, 61, 62, 63},
                        },
						{
							// Segment14 / Output14
							4,
							{0, 0, 0, 0},
							{56, 57, 58, 59},
						},
						{
							// Segment13 / Output13
							4,
							{0, 0, 0, 0},
							{52, 53, 54, 55},
						},
						{
							// Segment12 / Output12
							4,
							{0, 0, 0, 0},
							{48, 49, 50, 51},
						},
						{
							// Segment11 / Output11
							4,
							{0, 0, 0, 0},
							{44, 45, 46, 47},
						},
						{
							// Segment10 / Output10
							4,
							{0, 0, 0, 0},
							{40, 41, 42, 43},
						},
						{
							// Segment9 / Output9
							4,
							{0, 0, 0, 0},
							{36, 37, 38, 39},
						},
						{
							// Segment8 / Output8
							4,
							{0, 0, 0, 0},
							{32, 33, 34, 35},
						},
						{
							// Segment7 / Output7
							4,
							{0, 0, 0, 0},
							{28, 29, 30, 31},
						},
						{
							// Segment6 / Output6
							4,
							{0, 0, 0, 0},
							{24, 25, 26, 27},
						},
						{
							// Segment5 / Output5
							4,
							{0, 0, 0, 0},
							{20, 21, 22, 23},
						},
						{
							// Segment4 / Output4
							4,
							{0, 0, 0, 0},
							{16, 17, 18, 19},
						},
						{
							// Segment3 / Output3
							4,
							{0, 0, 0, 0},
							{12, 13, 14, 15},
						},
						{
							// Segment2 / Output2
							4,
							{0, 0, 0, 0},
							{8, 9, 10, 11},
						},
						{
							// Segment1 / Output1
							4,
							{0, 0, 0, 0},
							{4, 5, 6, 7},
						},
						{
							// Segment0 / Output0
							4,
							{0, 0, 0, 0},
							{0, 1, 2, 3},
						},

						//--- IST1 Segment mapping ---
						{
							// Segment15 / Output15
							4,
							{1, 1, 1, 1},
							{60, 61, 62, 63},
						},
						{
							// Segment14 / Output14
							4,
							{1, 1, 1, 1},
							{56, 57, 58, 59},
						},
						{
							// Segment13 / Output13
							4,
							{1, 1, 1, 1},
							{52, 53, 54, 55},
						},
						{
							// Segment12 / Output12
							4,
							{1, 1, 1, 1},
							{48, 49, 50, 51},
						},
						{
							// Segment11 / Output11
							4,
							{1, 1, 1, 1},
							{44, 45, 46, 47},
						},
						{
							// Segment10 / Output10
							4,
							{1, 1, 1, 1},
							{40, 41, 42, 43},
						},
						{
							// Segment9 / Output9
							4,
							{1, 1, 1, 1},
							{36, 37, 38, 39},
						},
						{
							// Segment8 / Output8
							4,
							{1, 1, 1, 1},
							{32, 33, 34, 35},
						},
						{
							// Segment7 / Output7
							4,
							{1, 1, 1, 1},
							{28, 29, 30, 31},
						},
						{
							// Segment6 / Output6
							4,
							{1, 1, 1, 1},
							{24, 25, 26, 27},
						},
						{
							// Segment5 / Output5
							4,
							{1, 1, 1, 1},
							{20, 21, 22, 23},
						},
						{
							// Segment4 / Output4
							4,
							{1, 1, 1, 1},
							{16, 17, 18, 19},
						},
						{
							// Segment3 / Output3
							4,
							{1, 1, 1, 1},
							{12, 13, 14, 15},
						},
						{
							// Segment2 / Output2
							4,
							{1, 1, 1, 1},
							{8, 9, 10, 11},
						},
						{
							// Segment1 / Output1
							4,
							{1, 1, 1, 1},
							{4, 5, 6, 7},
						},
						{
							// Segment0 / Output0
							4,
							{1, 1, 1, 1},
							{0, 1, 2, 3},
						},

						//--- IST2 Segment mapping ---
						{
							// Segment15 / Output15
							4,
							{2, 2, 2, 2},
							{60, 61, 62, 63},
						},
						{
							// Segment14 / Output14
							4,
							{2, 2, 2, 2},
							{56, 57, 58, 59},
						},
						{
							// Segment13 / Output13
							4,
							{2, 2, 2, 2},
							{52, 53, 54, 55},
						},
						{
							// Segment12 / Output12
							4,
							{2, 2, 2, 2},
							{48, 49, 50, 51},
						},
						{
							// Segment11 / Output11
							4,
							{2, 2, 2, 2},
							{44, 45, 46, 47},
						},
						{
							// Segment10 / Output10
							4,
							{2, 2, 2, 2},
							{40, 41, 42, 43},
						},
						{
							// Segment9 / Output9
							4,
							{2, 2, 2, 2},
							{36, 37, 38, 39},
						},
						{
							// Segment8 / Output8
							4,
							{2, 2, 2, 2},
							{32, 33, 34, 35},
						},
						{
							// Segment7 / Output7
							4,
							{2, 2, 2, 2},
							{28, 29, 30, 31},
						},
						{
							// Segment6 / Output6
							4,
							{2, 2, 2, 2},
							{24, 25, 26, 27},
						},
						{
							// Segment5 / Output5
							4,
							{2, 2, 2, 2},
							{20, 21, 22, 23},
						},
						{
							// Segment4 / Output4
							4,
							{2, 2, 2, 2},
							{16, 17, 18, 19},
						},
						{
							// Segment3 / Output3
							4,
							{2, 2, 2, 2},
							{12, 13, 14, 15},
						},
						{
							// Segment2 / Output2
							4,
							{2, 2, 2, 2},
							{8, 9, 10, 11},
						},
						{
							// Segment1 / Output1
							4,
							{2, 2, 2, 2},
							{4, 5, 6, 7},
						},
						{
							// Segment0 / Output0
							4,
							{2, 2, 2, 2},
							{0, 1, 2, 3},
						},

						//--- IST3 Segment mapping ---
						{
							// Segment15 / Output15
							4,
							{3, 3, 3, 3},
							{60, 61, 62, 63},
						},
						{
							// Segment14 / Output14
							4,
							{3, 3, 3, 3},
							{56, 57, 58, 59},
						},
						{
							// Segment13 / Output13
							4,
							{3, 3, 3, 3},
							{52, 53, 54, 55},
						},
						{
							// Segment12 / Output12
							4,
							{3, 3, 3, 3},
							{48, 49, 50, 51},
						},
						{
							// Segment11 / Output11
							4,
							{3, 3, 3, 3},
							{44, 45, 46, 47},
						},
						{
							// Segment10 / Output10
							4,
							{3, 3, 3, 3},
							{40, 41, 42, 43},
						},
						{
							// Segment9 / Output9
							4,
							{3, 3, 3, 3},
							{36, 37, 38, 39},
						},
						{
							// Segment8 / Output8
							4,
							{3, 3, 3, 3},
							{32, 33, 34, 35},
						},
						{
							// Segment7 / Output7
							4,
							{3, 3, 3, 3},
							{28, 29, 30, 31},
						},
						{
							// Segment6 / Output6
							4,
							{3, 3, 3, 3},
							{24, 25, 26, 27},
						},
						{
							// Segment5 / Output5
							4,
							{3, 3, 3, 3},
							{20, 21, 22, 23},
						},
						{
							// Segment4 / Output4
							4,
							{3, 3, 3, 3},
							{16, 17, 18, 19},
						},
						{
							// Segment3 / Output3
							4,
							{3, 3, 3, 3},
							{12, 13, 14, 15},
						},
						{
							// Segment2 / Output2
							4,
							{3, 3, 3, 3},
							{8, 9, 10, 11},
						},
						{
							// Segment1 / Output1
							4,
							{3, 3, 3, 3},
							{4, 5, 6, 7},
						},
						{
							// Segment0 / Output0
							4,
							{3, 3, 3, 3},
							{0, 1, 2, 3},
						},
                }
        },
};
