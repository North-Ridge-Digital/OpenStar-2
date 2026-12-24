// blender.cpp -- original: workspace\i2\libtsii\libtsiinet\blender.cpp
// Bodies from the original IL of TWC.Tsii.Blender (decomp_raw/libtsiinet/TWC.Tsii/Blender.cs).
#include "stdafx.h"
#include "blender.h"

namespace TWC { namespace Tsii {

Blender::Blender(Board^ b, Permissions p)
{
    _blender = b->GetBlender(p);
}

Blender::~Blender()
{
}

void Blender::Start()
{
    _blender->start();                                                      // vft +4
}

void Blender::GetFrame()
{
    _blender->getFrame();                                                   // vft +8
}

void Blender::PutFrame()
{
    _blender->putFrame();                                                   // vft +12
}

void Blender::GetVitc(unsigned char& hour, unsigned char& minute, unsigned char& second, unsigned char& frame)
{
    _blender->getVITC(hour, minute, second, frame);                         // vft +40
}

void Blender::SetAudioChannelVolume(unsigned char ch0, unsigned char ch1, unsigned char ch2,
                                    unsigned char ch3, unsigned char ch4, unsigned char ch5)
{
    _blender->setAudioChannelVolume(ch0, ch1, ch2, ch3, ch4, ch5);          // vft +52
}

void Blender::SetSizerParams(unsigned int xPos, unsigned int yPos, unsigned int width, unsigned int height)
{
    _blender->setSizerParams(xPos, yPos, width, height);                    // vft +44
}

void Blender::GetSizerParams(unsigned int& xPos, unsigned int& yPos, unsigned int& width, unsigned int& height)
{
    _blender->getSizerParams(xPos, yPos, width, height);                    // vft +48
}

}} // namespace TWC::Tsii
