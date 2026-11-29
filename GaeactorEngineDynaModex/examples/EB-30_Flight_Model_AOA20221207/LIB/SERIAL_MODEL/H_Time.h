//////////////////////////////////////////////////////////////////////////
/*
	类名	H_Time
    作者    何晓波
	用途	使用系统的时间计数器得到精确的时间

	接口	

			double getElapseTime() 
			得到从对象初始化开始以来的时间，单位为ms

  
			void init_time()
			显式调用的对象初始化构造函数
 	
    说明    
            由于vc6.0不支持unsigned _int64 到 double的转换,
            而且也不支持unsigned long long类型,所以只好以_int64代替
            这样损失了一倍的容量,但是限制于cpu的频率,要溢出需要几万年
            的时间,所以基本不用考虑溢出的问题
 */
//////////////////////////////////////////////////////////////////////////

#pragma once
#include <Windows.h>

class H_Time
{
private:
    LARGE_INTEGER cpuFreq;      //CPU频率
    LARGE_INTEGER createTime;   //对象建立时间
    bool          is_init;      //是否初始化

public:
    H_Time(void)
	{   
        init_time();
    }

    ~H_Time(void) {};

    //拷贝构造函数,赋值操作函数缺省

    const double getElapseTime() const //返回时间为ms
	{
		LARGE_INTEGER nowTime;   //现在的时间

		if (QueryPerformanceCounter(&nowTime)){
            return static_cast<double>(nowTime.QuadPart - createTime.QuadPart)/cpuFreq.QuadPart*1000; //从创建到调用这个函数的时间
        }else {
            return -1;  //没有搞精度性能计数器,返回-1
        }
	}

    void init_time() //初始化计时对象
	{
        if ( QueryPerformanceFrequency(&cpuFreq) && QueryPerformanceCounter(&createTime)) {
            is_init = true;
        }else {
            is_init = false;
            cpuFreq.QuadPart = 0;
            createTime.QuadPart = 0;
        }
	}

    const bool isInit() const //查询是否初始化成功
    {
        return is_init;
    }
};
