#pragma once


class   ColorBuffer
{
public:
	typedef unsigned char ubyte;
public:
	int     _width;
	int     _height;
	ubyte*  _data;

public:
	ColorBuffer(int w = 0, int h = 0)
	{
		_data = 0;
		resize(w, h);
	}

	~ColorBuffer()
	{
		if (_data)
		{
			delete[]_data;
		}
	}

	void    clearData()
	{
		if (_data)
		{
			memset(_data, 0, _width * _height * 4);
		}

	}
	/**
	*   修改缓冲区的大小
	*/
	void    resize(int w, int h)
	{
		_width = w;
		_height = h;

		if (_width == 0 || _height == 0)
		{
			return;
		}

		if (_data)
		{
			delete[]_data;
		}

		_data = new ubyte[_width * _height * 4];
		memset(_data, 0, _width * _height * 4);
	}

	/**
	*   更新缓冲区
	*/
	void    update(int x, int y, int w, int h, const void* data)
	{
		ubyte*  src = (ubyte*)data;
		int     pitch = _width * 4;
		int     pitch1 = w * 4;
		ubyte*  dst = _data + y * pitch + x * 4;


		for (int i = 0; i < h; ++i)
		{
			memcpy(dst, src, pitch1);
			dst += pitch;
			src += pitch1;
		}
	}
	/**
	*   采用该函数，进一步做优化，减少内存拷贝的此时
	*   减少内存的申请和释放
	*/
	void    bitBlt(int x, int y, int w, int h, int srcX, int srcY, int srcW, int srcH, const void* data)
	{
		ubyte*  src = (ubyte*)data;
		int     pitch = _width * 4;
		int     pitchSrc = srcW * 4;
		int     rowSize = w * 4;
		ubyte*  dst = _data + y * pitch + x * 4;
		ubyte*  src1 = src + srcY * pitchSrc + srcX * 4;

		for (int i = 0; i < h; ++i)
		{
			memcpy(dst, src1, rowSize);
			dst += pitch;
			src1 += pitchSrc;
		}
	}

};