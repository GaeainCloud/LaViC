#ifndef XTIMER_H_
#define XTIMER_H_
	/// 定义导出符
	/// ---------------------------------------------------------------------------------------
#if defined(_WIN32) || defined(_WIN64) || defined(WIN32)
	/// ---------------------------------------------------------------------------------------------
	#ifndef OS_IS_WIN
		#define OS_IS_WIN	
	#endif /// !OS_IS_WIN

#elif defined(_unix_) || defined(_linux_) || defined(_unix) || defined(_linux) || defined(__unix)  || defined (_apple_)
	/// ---------------------------------------------------------------------------------------------
	#ifndef OS_IS_LNIX
		#define OS_IS_LNIX	
	#endif /// !OS_IS_LNIX

#endif /// !defined(_WIN32) || defined(_WIN64) || defined(WIN32)


#if defined (OS_IS_WIN)
#include <wtypes.h>
#elif defined (OS_IS_LNIX)
#include <stdlib.h>
#include <unistd.h>
#include <stdio.h>
#include <signal.h>
#include <time.h>
#include <iostream>


#endif ///


#include <functional>


namespace geactorhub
{
	/// ----------------------------------------------------------------------------------------
	/// @brief: 定时器
	/// ----------------------------------------------------------------------------------------
    class  TimerDriver
	{
    public:

        typedef std::function<void ()> timer_callback_func;
        using uint = unsigned int;
        enum TimerType
        {
            /// 单次执行
            TIMER_TYPE_ONE_SHORT	= 0,
            /// 周期执行
            TIMER_TYPE_PERIODIC		= 1,
        };
        TimerDriver(const TimerType&& tt, timer_callback_func pcb);
        virtual ~TimerDriver();

        TimerDriver(const TimerDriver& instance) = delete;
        TimerDriver(const TimerDriver&& instance) = delete;
        TimerDriver& operator = (const TimerDriver& instance) = delete;
        TimerDriver& operator = (const TimerDriver&& instance) = delete;


		/// --------------------------------------------------------------------------------
		/// @brief: init_
		/// --------------------------------------------------------------------------------
        int init_(const TimerType&& tt, timer_callback_func pcb);


		/// --------------------------------------------------------------------------------
		/// @brief: begin_
		/// --------------------------------------------------------------------------------
        int startEventTime(const uint &interval_ms);


		/// --------------------------------------------------------------------------------
		/// @brief: end_
		/// --------------------------------------------------------------------------------
        int killEventTime();


        timer_callback_func m_pcallback_func;
    private:

        TimerType		m_timer_type;

#ifdef OS_IS_WIN

		/// 定时器ID
		UINT			timer_id_ = 0;
#elif  defined (OS_IS_LNIX)
		timer_t timerid = nullptr;
		struct sigevent sev;
		struct sigaction sa;
		struct itimerspec its;

		inline static void handler(int, siginfo_t* si, void*)
		{
			int index = 0;
			// std::cout << "\nAAAAAAAA=====index=" << ++index ;

            TimerDriver* pcb = reinterpret_cast<TimerDriver*>(si->si_value.sival_ptr);
			if (pcb)
            {
                pcb->m_pcallback_func();

				// std::cout << "\n2222333333=====index=" << ++index ;
			}
		}
#endif /// \


    };
}


#endif /// XTIMER_H_
