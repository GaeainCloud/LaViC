#include "TimerDriver.h"



#if defined (OS_IS_WIN)
#include <WinSock2.h>
#include <Windows.h>
#include <mmsystem.h>
#elif defined(OS_IS_LNIX)
	#define CLOCKID CLOCK_MONOTONIC
#endif ///


# if defined(OS_IS_WIN)
/// --------------------------------------------------------------------------------
/// @brief: TimerImp::TimeProc
/// --------------------------------------------------------------------------------
///
void CALLBACK TimeProc(UINT uTimerID, UINT uMsg, DWORD_PTR dwUser, DWORD_PTR dw1, DWORD_PTR dw2)
{
    geactorhub::TimerDriver* ptimer = (geactorhub::TimerDriver*)(dwUser);
    if (ptimer)
    {
        if (ptimer->m_pcallback_func)
        {
            ptimer->m_pcallback_func();
        }
    }
}

#endif /// endif



namespace geactorhub
{

	/// --------------------------------------------------------------------------------
    /// @brief: TimerDriver::TimerDriver
	/// --------------------------------------------------------------------------------
    TimerDriver::TimerDriver(const TimerType&& tt, timer_callback_func pcb)
        :m_pcallback_func(pcb),
        m_timer_type(tt)
#if defined(OS_IS_WIN)
        ,timer_id_(0)
#endif
	{
#if defined(OS_IS_WIN)
		;
#elif  defined (OS_IS_LNIX)
		const int signo = SIGRTMIN;

		// We create a static handler catches the signal SIG
		sa.sa_flags = SA_SIGINFO;
		sa.sa_sigaction = handler;
		sigemptyset(&sa.sa_mask);
		if (sigaction(signo, &sa, NULL) == -1)
			throw("Could not create signal handler");

		// Create the timer
		sev.sigev_notify = SIGEV_SIGNAL;
		sev.sigev_signo = signo;
		// Cruical is that the signal carries the pointer to this class instance here
		// because the handler just handles anything that comes in!
		sev.sigev_value.sival_ptr = this;
		// create the timer
		if (timer_create(CLOCKID, &sev, &timerid) == -1)
			throw("Could not create timer");
#endif ///
	}

    /// --------------------------------------------------------------------------------
    /// @brief: TimerImp::~TimerImp
    /// --------------------------------------------------------------------------------
    TimerDriver::~TimerDriver()
    {
        killEventTime();
    }


	/// --------------------------------------------------------------------------------
	/// @brief: TimerImp::init_
	/// --------------------------------------------------------------------------------
    int TimerDriver::init_(const TimerType&& tt, timer_callback_func pcb)
	{
        if ((TimerDriver::TIMER_TYPE_PERIODIC != tt) && (TimerDriver::TIMER_TYPE_ONE_SHORT != tt))
		{
			return 1;
		}

        m_timer_type		= tt;
        m_pcallback_func = pcb;
		
		return 0;
	}

	/// --------------------------------------------------------------------------------
	/// @brief: TimerImp::begin_
	/// --------------------------------------------------------------------------------
    int TimerDriver::startEventTime(const uint& interval_ms)
    {
        if (0 == interval_ms)
        {
            return 1;
        }

#if defined (OS_IS_WIN)
        this->killEventTime();
        timer_id_ = timeSetEvent(interval_ms,10,(LPTIMECALLBACK)TimeProc,(DWORD_PTR)this,m_timer_type);
        if(timer_id_ == NULL)
        {
            printf("time ID is not created\n");
            return 2;
        }

#elif defined(OS_IS_LNIX)
        switch (m_timer_type)
		{
        case (geactorhub::TimerDriver::TIMER_TYPE_PERIODIC):
			//starts after specified period of milliseconds
			its.it_value.tv_sec = interval_ms / 1000;
			its.it_value.tv_nsec = (interval_ms % 1000) * 1000000;
			its.it_interval.tv_sec = interval_ms / 1000;
			its.it_interval.tv_nsec = (interval_ms % 1000) * 1000000;
			break;
        case (geactorhub::TimerDriver::TIMER_TYPE_ONE_SHORT):
			//fires once after specified period of milliseconds
			its.it_value.tv_sec = interval_ms / 1000;
			its.it_value.tv_nsec = (interval_ms % 1000) * 1000000;
			its.it_interval.tv_sec = 0;
			its.it_interval.tv_nsec = 0;
			break;
		}

		int retttt = timer_settime(timerid, 0, &its, NULL); 
		if ( -1 == retttt)
		{
			perror("\n timer_settime \n error , ret=-1");
			return 2;
		}
			
#endif ///

		return 0;
	}

	/// --------------------------------------------------------------------------------
	/// @brief: TimerImp::end_
    /// --------------------------------------------------------------------------------
    int TimerDriver::killEventTime()
	{
#if defined (OS_IS_WIN)
		if (0 != timer_id_)
		{
			timeKillEvent(timer_id_);
			timer_id_ = 0;
        }
#elif defined(OS_IS_LNIX)

		if (nullptr != timerid)
		{
			struct itimerspec itsnew;
			itsnew.it_value.tv_sec = 0;
			itsnew.it_value.tv_nsec = 0;
			itsnew.it_interval.tv_sec = 0;
			itsnew.it_interval.tv_nsec = 0;
			timer_settime(timerid, 0, &itsnew, &its);
		
			timer_delete(timerid);
			// default action for signal handling
			signal(sev.sigev_signo, SIG_IGN);

			timerid = nullptr;
		}
		

#endif ///

		return 0;

	}
}
