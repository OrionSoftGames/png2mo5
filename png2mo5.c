#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include <stdbool.h>
#include "lodepng.h"

bool	ConvMO5(uint8_t *src, uint8_t *dst, int w, int h)
{
	uint8_t *form = dst;
	uint8_t *coul = &dst[(w*h)/8];
	uint8_t c1, c2, pix;
	int		x, y, p;

	if (w & 7)
	{
		printf("Image width must be multiple of 8 !\n");
		return (false);
	}

	for (y = 0; y < h; y++)
	{
		for (x = 0; x < w; x += 8)
		{
			pix = 0;
			c1 = c2 = 0xFF;
			for (p = 0; p < 8; p++, src++)
			{
				pix <<= 1;
				if (c1 == 0xFF)
				{
					c1 = *src;
					if (c1 >= 16)
					{
						printf("Image is not 16 colors !\n");
						return (false);
					}
				}
				if (c1 != *src)
				{
					if (c2 == 0xFF)
					{
						c2 = *src;
						if (c2 >= 16)
						{
							printf("Image is not 16 colors !\n");
							return (false);
						}
					}
					else if (c2 != *src)
					{
						printf("Error: more than 2 colors per 8 pixels at position X=%d Y=%d\n", x, y);
						return (false);
					}
					pix |= 1;
				}
			}
			if (c2 == 0xFF)
				c2 = 0;
			*form++ = pix;
			*coul++ = (c2 << 4) | c1;
		}
	}
	return (true);
}

void	*LoadPNG(char *filename, LodePNGColorType out_colorType, int out_bpp, void *palette, int *w, int *h, LodePNGColorType *in_colorType, int *in_bpp)
{
	unsigned char	*buffer;
	unsigned char	*image;
	size_t			buffersize;
	LodePNGState	decoder;

	lodepng_load_file(&buffer, &buffersize, filename);
	lodepng_state_init(&decoder);
	decoder.info_raw.colortype = out_colorType;
	decoder.info_raw.bitdepth = out_bpp;
	lodepng_decode(&image, w, h, &decoder, buffer, buffersize);
	free(buffer);

	if (decoder.error)
		return (NULL);

	if (in_colorType)	*in_colorType = decoder.info_png.color.colortype;
	if (in_bpp)
	{
		switch (decoder.info_png.color.colortype)
		{
			case LCT_RGB:
				*in_bpp = decoder.info_png.color.bitdepth * 3;
			break;

			case LCT_RGBA:
				*in_bpp = decoder.info_png.color.bitdepth * 4;
			break;

			default:
				*in_bpp = decoder.info_png.color.bitdepth;
			break;
		}
	}
	if (palette && (decoder.info_raw.colortype == LCT_PALETTE))
		memcpy(palette, decoder.info_png.color.palette, sizeof(int) * (1 << decoder.info_png.color.bitdepth));

	lodepng_state_cleanup(&decoder);

	return (image);
}

int main(int argc, char *argv[])
{
	uint8_t	*ig, *ptr;
	int		igw, igh;
	char	mopname[256];

	if (argc > 1)
	{
		ig = LoadPNG(argv[1], LCT_PALETTE, 8, NULL, &igw, &igh, NULL, NULL);
		if (ig)
		{
			FILE	*out;

			strcpy(mopname, argv[1]);
			strcpy(strstr(mopname, ".png"), ".im5");

			out = fopen(mopname, "wb");
			if (out)
			{
				int	i;
				uint8_t	*outdata;

				outdata = malloc((igw * igh) / 4);
				if (ConvMO5(ig, outdata, igw, igh))
					fwrite(outdata, 1, (igw * igh) / 4, out);
				free(outdata);

				fclose(out);
				printf("Image converted to '%s'\n", mopname);
			}
			else
				printf("cannot create '%s'\n", mopname);

			free(ig);
		}
		else
			printf("'%s' not found, not a png !\n", argv[1]);
	}
	else
	{
		printf("PNG TO MO5/TO7 convert utility - by Orion_ [2024]\nhttps://orionsoft.games/\n\n");
		printf("Usage: png2mo5 file.png\n\n");
		printf("The PNG file must be 4bits and use the given 'mo5.pal' palette.\n\n");
	}

	return (0);
}
