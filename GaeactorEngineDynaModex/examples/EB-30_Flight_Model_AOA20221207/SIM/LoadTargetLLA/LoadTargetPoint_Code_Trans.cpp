/* 控制律输入输出接口转化实现 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <sstream>
#include <fstream>
#include "LoadTargetPoint_Code_Trans.h"

#ifndef _DEFINED_TYPEDEF_FOR_BUS_HOME_INTERFACE_
#define _DEFINED_TYPEDEF_FOR_BUS_HOME_INTERFACE_  
typedef struct
    {
        double homelon[1];
        double homelat[1];
        double homealt[1];
    }BUS_TARGET_INTERFACE;
 #endif

BUS_TARGET_INTERFACE TargetLLA;
//控制律初始化函数

void readFile_init1()
{   
    using namespace std;
	//航路文件格式  
    double target_lla[3];
    
    ifstream ifs;
	string line;
	int row, pos, len;
    string::iterator itStr; 
    
	ifs.open("target.ini");
	getline(ifs,line);
    for (int i=0;i<4;i++)
	{
		getline(ifs,line);

		pos = 0;
		len = 0;

		itStr=line.begin();
		while(*itStr != '=')
		{
			++itStr;
			++pos;
		}
		while(itStr != line.end())
		{
			++itStr;
			++len;
		}
		string temp = line.substr(pos+1,pos+len-1);
		sscanf(temp.c_str(),"%lf", &target_lla[i]);
	} 
    TargetLLA.homelon[0] = target_lla[0];
    TargetLLA.homelat[0] = target_lla[1];
    TargetLLA.homealt[0] = target_lla[2];
	ifs.close();
}


void  TargetLLA_output(void *valArg)
{
	BUS_TARGET_INTERFACE *targetlla_out_states =(BUS_TARGET_INTERFACE*)valArg;
	
   memcpy(targetlla_out_states->homelon, TargetLLA.homelon,8);
   memcpy(targetlla_out_states->homelat, TargetLLA.homelat,8);
   memcpy(targetlla_out_states->homealt, TargetLLA.homealt,8);
}