#include "util.h"

// Primitive helper utilities, clamping, and screen control
int clampInt(int val, int minVal, int maxVal){
    if (val < minVal){
        return minVal;
    }
    if (val > maxVal){
        return maxVal;
    }
    return val;
}