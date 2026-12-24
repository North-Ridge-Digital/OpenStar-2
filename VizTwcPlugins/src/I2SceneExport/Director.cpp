// Director.cpp - Director, DirectorEvent, DirectorSoundTrack, DirectorSoundClip and
// DirectorSoundClipReader.
//
// INFERRED file name. These classes call the SecondsToFrames helpers of anonymous namespace
// ?A0xb22d1cc7 (decomp_raw/I2SceneExport/-Module-.cs), so they form one translation unit.
// Sources: decomp_raw/I2SceneExport/{Director,DirectorEvent,DirectorSoundTrack,DirectorSoundClip,
// DirectorSoundClipReader}.cs. All timing is converted from seconds to frames at 30 fps.
#include "SceneObjects.h"
#include "Common.h"

#include <evPlugin_EVEREST.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using namespace System;
using namespace System::Collections::Generic;
using namespace ISceneExport;

// ================================================================== Director

Director::Director(IScene^ scene, DIRECTOR director)
{
    this->scene = scene;
    id = director.id();
}

DIRECTOR Director::director()
{
    DIRECTOR result;
    result.id() = id;
    return result;
}

// Sound tracks of this director, parsed from "1 <scene>*STAGE*ANIMATION GET_DIRECTOR_DATA":
// after " #<id> ", every "{ SOUND " block before the next "{ DIRECTOR " contributes its
// "{ Track <channel>" and "{Clipname} #<id>" clip list.
IList<IDirectorSoundTrack^>^ Director::Tracks::get()
{
    String^ command = nullptr;
    List<IDirectorSoundTrack^>^ list = nullptr;
    const char* answer = NULL;
    command = String::Format("1 {0}*STAGE*ANIMATION GET_DIRECTOR_DATA", scene->Name);
    char buffer[256];
    CPluginHost::CopyString(buffer, 256, command);
    if (!EVEREST::send_command(buffer, &answer) || answer == NULL)
        return nullptr;
    if (answer == NULL || *answer != '{')
        return nullptr;
    list = gcnew List<IDirectorSoundTrack^>();
    _snprintf(buffer, 256, " #%d ", id);
    char* self = strstr((char*)answer, buffer);
    if (self != NULL)
    {
        char* nextDirector = strstr(self, "{ DIRECTOR ");
        char* sound = strstr(self, "{ SOUND ");
        while (sound != NULL && (sound <= nextDirector || nextDirector == NULL))
        {
            char* track = strstr(sound, "{ Track ");
            if (track != NULL)
            {
                int channel = atoi(track + 8);
                char* clips = strstr(track, "{Clipname} #");
                if (clips != NULL)
                {
                    int clipId = atoi(clips + 12);
                    list->Add(gcnew DirectorSoundTrack(channel, clipId, clips));
                }
            }
            sound = strstr(sound + 1, "{ SOUND ");
        }
    }
    return list;
}

// "1 #<id>*EVENT GET" answers "{<event id> <x> <y> <event id> ...}" (triples); one DirectorEvent
// per triple.
IList<IDirectorEvent^>^ Director::Events::get()
{
    String^ text = nullptr;
    array<String^>^ parts = nullptr;
    List<IDirectorEvent^>^ list = nullptr;
    const char* answer = NULL;
    char command[256];
    _snprintf(command, 256, "1 #%d*EVENT GET", id);
    if (!EVEREST::send_command(command, &answer) || answer == NULL)
        return nullptr;
    if (answer == NULL || *answer != '{')
        return nullptr;
    text = gcnew String(answer, 1, (int)(strlen(answer) - 3));
    parts = text->Split(L' ');
    int capacity = parts->Length / 3;
    list = gcnew List<IDirectorEvent^>(capacity);
    for (int i = 0; i < parts->Length - 2; i += 3)
    {
        int eventId = Int32::Parse(parts[i]);
        list->Add(gcnew DirectorEvent(eventId));
    }
    return list;
}

// "1 #<id>*END_TIME GET" (seconds), rounded to frames.
unsigned int Director::Duration::get()
{
    const char* answer = NULL;
    char command[256];
    _snprintf(command, 256, "1 #%d*END_TIME GET", id);
    if (!EVEREST::send_command(command, &answer) || answer == NULL)
        return 0;
    return SecondsToFramesUp(atof(answer));
}

// "1 #<id>*DATA GET" answers "DIRECTOR <start seconds> ...".
unsigned int Director::Start::get()
{
    String^ text = nullptr;
    array<String^>^ parts = nullptr;
    const char* answer = NULL;
    char command[256];
    _snprintf(command, 256, "1 #%d*DATA GET", id);
    if (!EVEREST::send_command(command, &answer))
        return 0;
    if (answer == NULL || strncmp(answer, "DIRECTOR ", 9) != 0)
        return 0;
    text = gcnew String(answer);
    parts = text->Split(L' ');
    double seconds = Double::Parse(parts[1]);
    return SecondsToFramesDown(seconds);
}

String^ Director::Name::get()
{
    const char* value = NULL;
    if (Valid && director().get_name(&value))
        return gcnew String(value);
    return nullptr;
}

bool Director::Valid::get()
{
    return director().valid() ? true : false;
}

String^ Director::ToString()
{
    return Name;
}

// ================================================================== DirectorEvent

DirectorEvent::DirectorEvent(int id)
{
    this->id = id;
}

DirectorEventDirection DirectorEvent::Direction::get()
{
    String^ name = nullptr;
    unsigned int start;
    DirectorEventType type;
    DirectorEventDirection direction;
    unsigned int duration;
    return GetData(name, start, type, direction, duration) ? direction : DirectorEventDirection::Both;
}

DirectorEventType DirectorEvent::Type::get()
{
    String^ name = nullptr;
    unsigned int start;
    DirectorEventType type;
    DirectorEventDirection direction;
    unsigned int duration;
    return GetData(name, start, type, direction, duration) ? type : DirectorEventType::Stop;
}

unsigned int DirectorEvent::Duration::get()
{
    String^ name = nullptr;
    unsigned int start;
    DirectorEventType type;
    DirectorEventDirection direction;
    unsigned int duration;
    if (GetData(name, start, type, direction, duration))
        return duration;
    return 0;
}

unsigned int DirectorEvent::Frame::get()
{
    String^ name = nullptr;
    unsigned int start;
    DirectorEventType type;
    DirectorEventDirection direction;
    unsigned int duration;
    if (GetData(name, start, type, direction, duration))
        return start;
    return 0;
}

String^ DirectorEvent::Name::get()
{
    String^ name = nullptr;
    unsigned int start;
    DirectorEventType type;
    DirectorEventDirection direction;
    unsigned int duration;
    if (GetData(name, start, type, direction, duration))
        return name;
    return nullptr;
}

String^ DirectorEvent::ToString()
{
    return Name;
}

// "1 #<id>*DATA GET" answers "KEYFRAME EVENT {<name>} <start s> <type> <direction> <duration s>".
bool DirectorEvent::GetData(String^% name, unsigned int% start, DirectorEventType% type, DirectorEventDirection% direction, unsigned int% duration)
{
    String^ text = nullptr;
    array<String^>^ parts = nullptr;
    const char* answer = NULL;
    char command[256];
    _snprintf(command, 256, "1 #%d*DATA GET", id);
    if (!EVEREST::send_command(command, &answer))
        return false;
    if (answer == NULL || strncmp(answer, "KEYFRAME EVENT {", 16) != 0)
        return false;
    try
    {
        const char* close = strchr(answer + 16, '}');
        if (close == NULL)
            return false;
        name = gcnew String(answer, 16, (int)(close - answer - 16));
        int offset = (int)(close - answer + 2);
        int length = (int)strlen(answer);
        text = gcnew String(answer, offset, length - offset);
        parts = text->Split(L' ');
        start = SecondsToFramesDown(Double::Parse(parts[0]));
        type = (DirectorEventType)Enum::Parse(DirectorEventType::typeid, parts[1], true);
        direction = (DirectorEventDirection)Enum::Parse(DirectorEventDirection::typeid, parts[2], true);
        duration = SecondsToFramesUp(Double::Parse(parts[3]));
        return true;
    }
    catch (Exception^)
    {
        return false;
    }
}

// ================================================================== DirectorSoundTrack

// clipString points at "{Clipname} #..."; the clip list is the text inside the third top-level
// brace group from there.
DirectorSoundTrack::DirectorSoundTrack(int channel, int id, const char* clipString)
{
    String^ text = nullptr;
    DirectorSoundClipReader^ reader = nullptr;
    DirectorSoundClip^ clip = nullptr;
    this->channel = channel;
    this->id = id;
    clips = gcnew List<IDirectorSoundClip^>();
    const char* p = clipString;
    int group = 0;
    int depth = 0;
    for (; p != NULL && *p != '\0'; p++)
    {
        if (*p == '{')
        {
            if (depth == 0)
                clipString = p + 1;
            depth++;
        }
        if (*p != '}')
            continue;
        depth--;
        if (depth == 0)
        {
            if (group == 2)
                break;
            group++;
        }
        else if (depth < 0)
        {
            break;
        }
    }
    text = gcnew String(clipString, 0, (int)(p - clipString));
    reader = gcnew DirectorSoundClipReader(text);
    while (true)
    {
        clip = reader->Read();
        if (clip == nullptr)
            break;
        clips->Add(clip);
    }
}

String^ DirectorSoundTrack::Name::get()
{
    return String::Concat("Track ", channel);
}

String^ DirectorSoundTrack::ToString()
{
    return Name;
}

// ================================================================== DirectorSoundClip

// Faithful quirk: the file name keeps everything after "\data\" of "...\data\audio\..." (the
// offset is +6, not the full length of the marker), i.e. "audio\<file>".
DirectorSoundClip::DirectorSoundClip(int id, float frame, float start, float end, String^ filename)
{
    this->frame = SecondsToFramesDown(frame);
    this->start = start;
    this->end = end;
    int index = filename->IndexOf("\\data\\audio\\");
    if (index > 0)
        this->filename = filename->Substring(index + 6);
    else
        this->filename = filename;
}

unsigned int DirectorSoundClip::Duration::get()
{
    return SecondsToFramesUp((double)end - (double)start);
}

String^ DirectorSoundClip::ToString()
{
    return FileName;
}

// ================================================================== DirectorSoundClipReader

// Clip record: "<id> <frame s> <start s> <end s> {<file>} {<second file>} ".
DirectorSoundClipReader::DirectorSoundClipReader(String^ data)
{
    this->data = data;
    index = 0;
}

DirectorSoundClip^ DirectorSoundClipReader::Read()
{
    String^ filename = nullptr;
    String^ unused = nullptr;
    if (index >= data->Length)
        return nullptr;
    int id = ReadInt();
    float frame = ReadFloat();
    float start = ReadFloat();
    float end = ReadFloat();
    filename = ReadFilename();
    unused = ReadFilename();
    return gcnew DirectorSoundClip(id, frame, start, end, filename);
}

int DirectorSoundClipReader::ReadInt()
{
    int space = data->IndexOf(L' ', index);
    int result = Int32::Parse(data->Substring(index, space - index));
    index = space + 1;
    return result;
}

float DirectorSoundClipReader::ReadFloat()
{
    int space = data->IndexOf(L' ', index);
    float result = Single::Parse(data->Substring(index, space - index));
    index = space + 1;
    return result;
}

String^ DirectorSoundClipReader::ReadFilename()
{
    String^ result = nullptr;
    int open = data->IndexOf(L'{', index);
    int close = data->IndexOf(L'}', index);
    result = data->Substring(index + 1, close - index - 1);
    index = close + 2;
    return result;
}
