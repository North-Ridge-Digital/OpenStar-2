// DirectoryImpl.cpp - Viz.Remoting.Directory over Viz database commands (own translation unit,
// literals ?A0x524832bc). A directory is a Viz database path such as "IMAGE" or "SCENE"; its
// listing comes from "<n> <path> GET_DETAIL GET" (files) and "<n> <path> GET_GROUPS_DETAIL GET"
// (sub directories), executed on the render thread through CVizRemotingService::SendCommand.
// Every occurrence of the path in the answer starts an entry that ends at the next blank.
#include "stdafx.h"
#include "Impl.h"
#include "VizRemotingService.h"

// IL 0x10003d60 get_Files
IEnumerable<File^>^ DirectoryImpl::Files::get()
{
    List<File^>^ list = nullptr;
    String^ entry = nullptr;
    CString p(path);
    CString* answer = NULL;
    unsigned int command_id = 1;
    char command[256];
    _snprintf(command, 256, "%d %s GET_DETAIL GET", command_id++, (const char*)p);
    if (!CVizRemotingService::SendCommand(command, &answer) || answer == NULL)
        throw gcnew Exception();
    list = gcnew List<File^>();
    for (char* s = (char*)strstr((const char*)*answer, (const char*)p); s != NULL; s = strstr(s + 1, (const char*)p))
    {
        char* end = strchr(s, ' ');
        if (end != NULL)
        {
            entry = gcnew String(s, 0, (int)(end - s));
            list->Add(gcnew FileImpl(entry));
        }
    }
    delete answer;
    return list;
}

// IL 0x10003e64 get_Directories (command number 65535)
IEnumerable<Directory^>^ DirectoryImpl::Directories::get()
{
    List<Directory^>^ list = nullptr;
    String^ entry = nullptr;
    CString p(path);
    CString* answer = NULL;
    unsigned int command_id = 65535;
    char command[256];
    _snprintf(command, 256, "%d %s GET_GROUPS_DETAIL GET", command_id++, (const char*)p);
    if (!CVizRemotingService::SendCommand(command, &answer) || answer == NULL)
        throw gcnew Exception();
    list = gcnew List<Directory^>();
    for (char* s = (char*)strstr((const char*)*answer, (const char*)p); s != NULL; s = strstr(s + 1, (const char*)p))
    {
        char* end = strchr(s, ' ');
        if (end != NULL)
        {
            entry = gcnew String(s, 0, (int)(end - s));
            list->Add(gcnew DirectoryImpl(entry));
        }
    }
    delete answer;
    return list;
}
