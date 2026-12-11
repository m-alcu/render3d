#pragma once

#include <algorithm>
#include <vector>


namespace render3d {
class ZBuffer
{
public:
	ZBuffer( int width, int height )
		:
		width( width ),
		height( height ),
		buffer( static_cast<size_t>(width) * height, 1.0f )
	{}
	void Clear()
	{
		// Maximum depth in normalized device coordinates (NDC)
		std::fill( buffer.begin(), buffer.end(), 1.0f );
	}
	void Resize( int w,int h )
	{
		if( w == width && h == height ) return;
		width = w;
		height = h;
		buffer.assign( static_cast<size_t>(width) * height, 1.0f );
	}
	bool TestAndSet( int pos, float depth )
	{
		float& depthInBuffer = buffer[pos];
		if( depth < depthInBuffer )
		{
			depthInBuffer = depth;
			return true;
		}
		return false;
	}
	void Set( int pos,float depth )
	{
		buffer[pos] = depth;
	}
	float Get( int pos ) const
	{
		return buffer[pos];
	}
	int GetWidth() const { return width; }
	int GetHeight() const { return height; }
private:
	int width;
	int height;
	std::vector<float> buffer;
};

}  // namespace render3d
