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
static bool whitespace(char c){
        if(c==' '||c=='\n'||c=='\r'||c=='\t')
        return 1;
        else return 0;
    }
void trimWhitespace(char* str){
    if(str == nullptr){
        return;
    }
    int i = 0;
    for( ; str[i]!='\0'; i++){
    }
    int length = i;

    //from the eND
    for(int e = length - 1; e >= 0; e--){
        if(whitespace(str[e])==1){
            str[e] = '\0';
        }
        else{
            break;                 
        }
    }

    //where it starts
    int start = 0;
    for( ; str[start]!='\0'; start++){
        if(whitespace(str[start])==0){
            break;                
        }
    }

    // copy if start has junk chars
    int j = 0;
    for(int k = start; str[k]!='\0'; k++){
        str[j] = str[k];
        j++;
    }
    str[j] = '\0';              

}
bool stringEquals(const char* a, const char* b){
    if(a == nullptr || b == nullptr){
    return 0;
}
    for (int i = 0; (a[i]!='\0'|| b[i]!='\0') ; i++)
    {
        if (a[i]!=b[i])
            return 0;
    }
    return 1;
}