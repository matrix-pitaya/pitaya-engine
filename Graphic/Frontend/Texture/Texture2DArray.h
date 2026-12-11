#pragma once

#include<Graphic/Common/Identifier.h>
#include<Graphic/Common/PixelFormat.h>

namespace Pitaya::Graphic
{
    class RHIDevice;
    struct Texture2DArray
    {
        struct Factory
        {
            friend class RHIDevice;
        private:
            static Texture2DArray Create(int width, int height, int layers, PixelFormat format);
            static void Destroy(Texture2DArray);
        };

        Pitaya::Graphic::Identifier<Texture2DArray> Id = 0;
	    Pitaya::Graphic::Identifier<Texture2DArray> SamplerId = 0;
    };
}
