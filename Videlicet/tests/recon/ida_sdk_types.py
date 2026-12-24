"""Apply the plug-in SDK prototypes (D:\\Program Files (x86)\\vizrt\\viz\\src\\evPlugin_PLUGINEXTERN.h, __cdecl) to the evRegister* / evSetXxx / evSendGui* functions of a plug-in's
database, so the decompiler shows every call with the SDK's argument list (without it, a stack-passed float or a trailing pointer is sometimes dropped from the call:
`evRegisterParameterFloat("clipLeft", "Clip Left", 0.0, 0.0)`, and a `this` register argument is invented). Call before the first decompile.
"""
import re

import ida_name
import ida_typeinf

PROTOS = {
    "evRegisterPlugin": "void __cdecl evRegisterPlugin(const char *name);",
    "evRegisterPluginFolder": "void __cdecl evRegisterPluginFolder(const char *folder);",
    "evRegisterPluginType": "void __cdecl evRegisterPluginType(int type);",
    "evRegisterUseLOD": "void __cdecl evRegisterUseLOD(bool value);",
    "evRegisterUseEvents": "void __cdecl evRegisterUseEvents(bool value);",
    "evRegisterParameterFloat": "void __cdecl evRegisterParameterFloat(const char *name, const char *label, float def, float min, float max);",
    "evRegisterParameterInt": "void __cdecl evRegisterParameterInt(const char *name, const char *label, int def, int min, int max);",
    "evRegisterParameterBool": "void __cdecl evRegisterParameterBool(const char *name, const char *label, bool def);",
    "evRegisterParameterColor": "void __cdecl evRegisterParameterColor(const char *name, const char *label, unsigned long def);",
    "evRegisterParameterRadio": "void __cdecl evRegisterParameterRadio(const char *name, const char *label, int def, const char **valuelabels);",
    "evRegisterParameterString": "void __cdecl evRegisterParameterString(const char *name, const char *label, const char *def, int widgetlen, int maxlen, const char *check);",
    "evRegisterParameterFileSelector": "void __cdecl evRegisterParameterFileSelector(const char *name, const char *label, const char *pathdef, const char *filedef, const char *filterdef);",
    "evRegisterParameterDirSelector": "void __cdecl evRegisterParameterDirSelector(const char *name, const char *label, const char *pathdef);",
    "evRegisterParameterText": "void __cdecl evRegisterParameterText(const char *name, const char *def, int width, int height);",
    "evRegisterInfoText": "void __cdecl evRegisterInfoText(const char *name, const char *text);",
    "evRegisterParameterList": "void __cdecl evRegisterParameterList(const char *name, const char *header, int def, const char **listvalues, int width, int height);",
    "evRegisterParameterImage": "void __cdecl evRegisterParameterImage(const char *name, const char *label, const char *def);",
    "evRegisterParameterFont": "void __cdecl evRegisterParameterFont(const char *name, const char *label, const char *def);",
    "evRegisterParameterHList": "void __cdecl evRegisterParameterHList(const char *name, const char *header, int def, const char **listvalues, char separator, int width, int height);",
    "evRegisterParameterContainer": "void __cdecl evRegisterParameterContainer(const char *name, const char *label, char *def);",
    "evRegisterParameterData": "void __cdecl evRegisterParameterData(char *name);",
    "evRegisterParameterResourcesList": "void __cdecl evRegisterParameterResourcesList(char *name);",
    "evHideParameter": "void __cdecl evHideParameter(void);",
    "evSetDefaultAnimateParameter": "void __cdecl evSetDefaultAnimateParameter(bool bValue);",
    "evSetAnimateParameter": "void __cdecl evSetAnimateParameter(bool bValue);",
    "evSetDefaultNotifyParameter": "void __cdecl evSetDefaultNotifyParameter(bool bValue);",
    "evSetNotifyParameter": "void __cdecl evSetNotifyParameter(bool bValue);",
    "evRegisterUserData": "void __cdecl evRegisterUserData(int iSize);",
    "evRegisterTotalSize": "void __cdecl evRegisterTotalSize(int iTotalSize);",
    "evRegisterPushButton": "void __cdecl evRegisterPushButton(const char *name, const char *label, int handle);",
    "evSendGuiStatus": "void __cdecl evSendGuiStatus(char *name, int state);",
    "evSendGuiParameterShow": "void __cdecl evSendGuiParameterShow(char *name, int state);",
}


def apply_all(named_eas):
    """named_eas: {address: SDK function name}; returns the number of prototypes applied."""
    done = 0
    for ea, name in named_eas.items():
        decl = PROTOS.get(name)
        if decl is None:
            continue
        tif = ida_typeinf.tinfo_t()
        if ida_typeinf.parse_decl(tif, None, decl, ida_typeinf.PT_SIL) is None:
            continue
        if ida_name.get_name(ea).startswith("__imp_"):  # `call ds:__imp__evRegister...`: the import slot holds a pointer to the function
            ptr = ida_typeinf.tinfo_t()
            ptr.create_ptr(tif)
            tif = ptr
        if ida_typeinf.apply_tinfo(ea, tif, ida_typeinf.TINFO_DEFINITE):
            done += 1
    return done
