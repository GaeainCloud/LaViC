/* 控制律输入输出接口转化实现 */
#include "LoadHomePoint_Code_Trans.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <fstream>
#include <sstream>

#ifndef _DEFINED_TYPEDEF_FOR_BUS_HOME_INTERFACE_
#define _DEFINED_TYPEDEF_FOR_BUS_HOME_INTERFACE_
typedef struct {
    double homelon[1];
    double homelat[1];
    double homealt[1];
    double homeroll[1];
    double homepitch[1];
    double homeyaw[1];
} BUS_HOME_INTERFACE;
#endif

BUS_HOME_INTERFACE HomeLLA;
// 控制律初始化函数
extern "C" {
void readFile_init();
void HomeLLA_output(void *valArg);
}


void readFile_init() {
    using namespace std;
    // 航路文件格式
    double home_lla[6];

    ifstream         ifs;
    string           line;
    int              row, pos, len;
    string::iterator itStr;

    ifs.open("home.ini");
    getline(ifs, line);
    for (int i = 0; i < 6; i++) {
        getline(ifs, line);

        pos = 0;
        len = 0;

        itStr = line.begin();
        while (*itStr != '=') {
            ++itStr;
            ++pos;
        }
        while (itStr != line.end()) {
            ++itStr;
            ++len;
        }
        string temp = line.substr(pos + 1, pos + len - 1);
        sscanf(temp.c_str(), "%lf", &home_lla[i]);
    }
    HomeLLA.homelon[0] = home_lla[0];
    HomeLLA.homelat[0] = home_lla[1];
    HomeLLA.homealt[0] = home_lla[2];
    HomeLLA.homeroll[0] = home_lla[3];
    HomeLLA.homepitch[0] = home_lla[4];
    HomeLLA.homeyaw[0] = home_lla[5];
    ifs.close();
}

void HomeLLA_output(void *valArg) {
    BUS_HOME_INTERFACE *homella_out_states = (BUS_HOME_INTERFACE *)valArg;

    memcpy(homella_out_states->homelon, HomeLLA.homelon, 8);
    memcpy(homella_out_states->homelat, HomeLLA.homelat, 8);
    memcpy(homella_out_states->homealt, HomeLLA.homealt, 8);
    memcpy(homella_out_states->homeroll, HomeLLA.homeroll, 8);
    memcpy(homella_out_states->homepitch, HomeLLA.homepitch, 8);
    memcpy(homella_out_states->homeyaw, HomeLLA.homeyaw, 8);
}