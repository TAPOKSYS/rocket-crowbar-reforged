#pragma once
#include <math.h>

#define BUTTONS_THUMB 16
#define BUTTONS_THUMB_BYTES ( BUTTONS_THUMB * BUTTONS_THUMB * 3 )
#define BUTTONS_MAX_ERROR 11.0f
#define BUTTONS_MIN_LIKE  0.93f

inline void ButtonsThumb( const unsigned char *rgb, int w, int h, unsigned char *out )
{
	for ( int ty = 0; ty < BUTTONS_THUMB; ++ty )
		for ( int tx = 0; tx < BUTTONS_THUMB; ++tx )
		{
			int x0 = tx * w / BUTTONS_THUMB, x1 = ( tx + 1 ) * w / BUTTONS_THUMB;
			int y0 = ty * h / BUTTONS_THUMB, y1 = ( ty + 1 ) * h / BUTTONS_THUMB;
			if ( x1 <= x0 ) x1 = x0 + 1;
			if ( y1 <= y0 ) y1 = y0 + 1;
			for ( int c = 0; c < 3; ++c )
			{
				int sum = 0;
				for ( int y = y0; y < y1; ++y )
					for ( int x = x0; x < x1; ++x )
						sum += rgb[( y * w + x ) * 3 + c];
				const int n = ( x1 - x0 ) * ( y1 - y0 );
				out[( ty * BUTTONS_THUMB + tx ) * 3 + c] = (unsigned char)( ( sum + n / 2 ) / n );
			}
		}
}

inline bool ButtonsMatch( const unsigned char *orig, const unsigned char *seen, float *error, float *gamma )
{
	float ma = 0, mb = 0;
	for ( int i = 0; i < BUTTONS_THUMB_BYTES; ++i )
	{
		ma += orig[i];
		mb += seen[i];
	}
	ma /= BUTTONS_THUMB_BYTES;
	mb /= BUTTONS_THUMB_BYTES;
	float ab = 0, aa = 0, bb = 0;
	for ( int i = 0; i < BUTTONS_THUMB_BYTES; ++i )
	{
		ab += ( orig[i] - ma ) * ( seen[i] - mb );
		aa += ( orig[i] - ma ) * ( orig[i] - ma );
		bb += ( seen[i] - mb ) * ( seen[i] - mb );
	}
	if ( aa <= 0 || bb <= 0 || ab / sqrtf( aa * bb ) < BUTTONS_MIN_LIKE )
		return false;
	float best = 1e9f, bestGamma = 1.0f;
	for ( int step = 0; step <= 24; ++step )
	{
		const float g = 0.6f + 0.05f * step;
		float sum = 0;
		for ( int i = 0; i < BUTTONS_THUMB_BYTES; ++i )
		{
			const float d = 255.0f * powf( orig[i] / 255.0f, g ) - seen[i];
			sum += d * d;
		}
		if ( sum < best )
		{
			best = sum;
			bestGamma = g;
		}
	}
	*error = sqrtf( best / BUTTONS_THUMB_BYTES );
	*gamma = bestGamma;
	return *error <= BUTTONS_MAX_ERROR;
}
