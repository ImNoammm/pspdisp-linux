/*
  pspdisp-min: hardware MJPEG decode.
*/
#include <pspkernel.h>
#include <pspjpeg.h>
#include <psputility.h>
#include "jpeg.h"
#include "shared.h"

static unsigned char __attribute__((aligned(16))) l_pixels[480 * 272 * 4];
static bool l_available = false;
static bool l_created = false;
static bool l_rotated = false;   /* current decoder geometry: portrait? */

bool jpegInit(void)
{
  if (sceUtilityLoadModule(PSP_MODULE_AV_AVCODEC) < 0)
    return false;
  if (sceJpegInitMJpeg() != 0)
    return false;
  if (sceJpegCreateMJpeg(480, 272) != 0)
    return false;

  l_rotated = false;
  l_created = true;
  l_available = true;
  return true;
}

void jpegTerm(void)
{
  if (!l_available)
    return;
  if (l_created) sceJpegDeleteMJpeg();
  l_created = false;
  sceJpegFinishMJpeg();
  sceUtilityUnloadModule(PSP_MODULE_AV_AVCODEC);
  l_available = false;
}

unsigned int *jpegDecode(unsigned char *data, int size, unsigned int rotation)
{
  if (!l_available)
    return NULL;

  bool rotated = (rotation == COM_FLAGS_IMAGE_IS_ROTATED_90_DEG) ||
                 (rotation == COM_FLAGS_IMAGE_IS_ROTATED_270_DEG);

  /* The MJPEG decoder is created for a fixed geometry; portrait frames need a
     272x480 decoder. Only recreate when the orientation actually flips. */
  int width = rotated ? 272 : 480;
  int height = rotated ? 480 : 272;
  if (!l_created || rotated != l_rotated)
  {
    if (l_created) sceJpegDeleteMJpeg();
    l_created = sceJpegCreateMJpeg(width, height) == 0;
    if (!l_created) return NULL;
    l_rotated = rotated;
  }

  if (sceJpegDecodeMJpeg(data, size, l_pixels, 0) != ((width << 16) | height))
    return NULL;

  /* Flush so the GU can texture the freshly decoded buffer. */
  sceKernelDcacheWritebackInvalidateAll();
  return (unsigned int *)l_pixels;
}
