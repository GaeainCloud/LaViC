#ifndef SerialManager_h__
#define SerialManager_h__
/*	BAUD rate setting	*/
#define B50			0x00
#define B75			0x01
#define B110		0x02
#define B134		0x03
#define B150		0x04
#define B300		0x05
#define B600		0x06
#define B1200		0x07
#define B1800		0x08
#define B2400		0x09
#define B4800		0x0A
#define B7200		0x0B
#define B9600		0x0C
#define B19200		0x0D
#define B38400		0x0E
#define B57600		0x0F
#define B115200 	0x10
#define B230400 	0x11
#define B460800 	0x12
#define B921600 	0x13

/*	MODE setting		*/
#define BIT_5		0x00			/* Word length define	*/
#define BIT_6		0x01
#define BIT_7		0x02
#define BIT_8		0x03

#define STOP_1		0x00			/* Stop bits define	*/
#define STOP_2		0x04

#define P_EVEN		0x18			/* Parity define	*/
#define P_ODD		0x08
#define P_SPC		0x38
#define P_MRK		0x28
#define P_NONE		0x00

/*	MODEM CONTROL setting	*/
#define C_DTR		0x01
#define C_RTS		0x02

/*	MODEM LINE STATUS	*/
#define S_CTS		0x01
#define S_DSR		0x02
#define S_RI		0x04
#define S_CD		0x08

#ifdef  __cplusplus
extern "C"  {
#endif  /* __cplusplus */
    //串口相关函数
    const int  SerialOpen(const int port, const int baud, const int mode, const int flowMode = 0);
    const bool SerialSetIoctl(const int port, const int baud, const int mode);
    const bool SerialSetFlowMode(const int port, const int flowMode);
    const bool SerialSetReadTimeOuts(const int port, const int timeOuts = 0);
    const bool SerialSetWriteTimeOuts(const int port, const int timeOuts = 0);
    const int  SerialClose(const int port);
    const bool SerialWrite(const int port, void * prtData, const unsigned int len);
    const int  SerialRead(const int port, void *prtData, const unsigned int len);
#ifdef  __cplusplus
};
#endif
#endif // SerialManager_h__
