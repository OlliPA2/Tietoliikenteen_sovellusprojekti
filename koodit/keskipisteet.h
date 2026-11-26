#ifndef KESKIPISTEET_H
#define KESKIPISTEET_H

// K-means-klusteroinnilla opetetut keskipisteet
// Rivin sisällä: {sensorvalue_a, sensorvalue_b, sensorvalue_c}
// Indeksit: 0 = X, 1 = -X, 2 = Y, 3 = -Y, 4 = Z, 5 = -Z

const float KESKIPISTEET[6][3] = {
    {1202.27f, 1516.60f, 1510.03f},  // 0: X
    {1465.30f, 1188.10f, 1499.54f},  // 1: -X
    {1503.30f, 1439.42f, 1809.10f},  // 2: Y
    {1806.85f, 1476.40f, 1483.91f},  // 3: -Y
    {1553.61f, 1792.74f, 1559.49f},  // 4: Z
    {1502.47f, 1561.09f, 1208.57f},  // 5: -Z
};

#endif