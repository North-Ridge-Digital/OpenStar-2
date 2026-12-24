// SceneObjects.cpp - Container, Image, Texture, Stage, CurrentScene and Scene.
//
// INFERRED file name and grouping: these classes use only COMDAT string literals (??_C@...) and
// no anonymous-namespace data, so they cannot be assigned to a translation unit from the image;
// the fourth translation unit with its own copy of Common.h (?A0x601be2c5) is the likely home.
// Sources: decomp_raw/I2SceneExport/{Container,Image,Texture,Stage,CurrentScene,Scene}.cs.
#include "SceneObjects.h"
#include "Common.h"

#include <evPlugin_EVEREST.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

using namespace System;
using namespace System::Collections::Generic;
using namespace ISceneExport;

// ================================================================== Image

Image::Image(IMAGE image)
{
    id = image.id();
}

Image::Image(int id)
{
    this->id = id;
}

IMAGE Image::image()
{
    IMAGE result;
    result.id() = id;
    return result;
}

int Image::Height::get()
{
    int width, height;
    if (Valid && image().get_size(&width, &height))
        return height;
    return 0;
}

int Image::Width::get()
{
    int width, height;
    if (Valid && image().get_size(&width, &height))
        return width;
    return 0;
}

// For a dynamic image ("#<id>" location) the scene shown in it. Faithful quirk: the answer is
// returned only when it starts with "ERROR" (strncmp(...) == 0); otherwise an empty string.
String^ Image::DynamicScenePath::get()
{
    char* location = NULL;
    char result[256];
    result[0] = '\0';
    if (Valid && image().get_location(&location) && *location == '#')
    {
        const char* answer = NULL;
        char command[256];
        _snprintf(command, 256, "1 IMAGE*%s*DYNAMIC*SUBSCENE*SCENE GET", location);
        if (!EVEREST::send_command(command, &answer) || answer == NULL || strncmp(answer, "ERROR", 6) != 0)
            return gcnew String(result);
        return gcnew String(answer);
    }
    return gcnew String(result);
}

// "image/<path>" of the blend image of a "<3dTX>" location.
String^ Image::BlendPath::get()
{
    char* location = NULL;
    char result[256];
    result[0] = '\0';
    if (Valid && image().get_location(&location) && *location != '#')
    {
        char* blend = strstr(location, "<3dTX>");
        if (blend != NULL)
            _snprintf(result, 256, "image/%s", blend + 6);
    }
    return gcnew String(result);
}

// "image/<path>" of the alpha image of an "<RGBA>" location.
String^ Image::AlphaPath::get()
{
    char* location = NULL;
    char result[256];
    result[0] = '\0';
    if (Valid && image().get_location(&location) && *location != '#')
    {
        char* alpha = strstr(location, "<RGBA>");
        if (alpha != NULL)
            _snprintf(result, 256, "image/%s", alpha + 6);
    }
    return gcnew String(result);
}

// "image/<location>" up to the first '<'.
String^ Image::Path::get()
{
    char* location = NULL;
    char result[256];
    result[0] = '\0';
    if (Valid && image().get_location(&location) && *location != '#')
    {
        _snprintf(result, 256, "image/%s", location);
        char* tag = strchr(result, '<');
        if (tag != NULL)
            *tag = '\0';
    }
    return gcnew String(result);
}

bool Image::Valid::get()
{
    return image().valid() ? true : false;
}

String^ Image::ToString()
{
    return Path;
}

// ================================================================== Texture

Texture::Texture(TEXTURE texture)
{
    id = texture.id();
}

Texture::Texture(int id)
{
    this->id = id;
}

TEXTURE Texture::texture()
{
    TEXTURE result;
    result.id() = id;
    return result;
}

IImage^ Texture::Image::get()
{
    IMAGE image;
    if (Valid && texture().get_image(image))
        return gcnew ::Image(image);
    return nullptr;
}

int Texture::ImageHeight::get()
{
    if (Image != nullptr)
        return Image->Height;
    return 0;
}

int Texture::ImageWidth::get()
{
    if (Image != nullptr)
        return Image->Width;
    return 0;
}

TextureCompression Texture::Compression::get()
{
    TEXTURE::compression compression;
    return (TextureCompression)((Valid && texture().get_compression(&compression)) ? compression : (TEXTURE::compression)0);
}

void Texture::Compression::set(TextureCompression value)
{
    if (Valid)
        texture().set_compression((TEXTURE::compression)value);
}

void Texture::Optimization::set(TextureOptimization value)
{
    if (Valid)
        texture().set_optimize((TEXTURE::optimize)value);
}

bool Texture::Valid::get()
{
    return texture().valid() ? true : false;
}

String^ Texture::ToString()
{
    return String::Format("TEXTURE*#{0}", Id);
}

// ================================================================== Stage

Stage::Stage(IScene^ scene, STAGE stage)
{
    this->scene = scene;
    id = stage.id();
}

STAGE Stage::stage()
{
    STAGE result;
    result.id() = id;
    return result;
}

IList<IDirector^>^ Stage::Directors::get()
{
    List<IDirector^>^ list = nullptr;
    DIRECTOR directors[25];
    int count = stage().get_director_list(directors, 25);
    if (count >= 0)
    {
        list = gcnew List<IDirector^>(count);
        for (int i = 0; i < count; i++)
            list->Add(gcnew ::Director(scene, directors[i]));
        return list;
    }
    return nullptr;
}

bool Stage::Valid::get()
{
    return stage().valid() ? true : false;
}

IDirector^ Stage::FindDirector(String^ name)
{
    DIRECTOR director;
    char buffer[256];
    if (stage().get_director(CPluginHost::CopyString(buffer, 256, name), director))
        return gcnew ::Director(scene, director);
    return nullptr;
}

// ================================================================== Container

Container::Container(IScene^ scene, CONTAINER container)
{
    this->scene = scene;
    id = container.id();
}

Container::Container(IScene^ scene, int id)
{
    this->scene = scene;
    this->id = id;
}

Container::Container(IScene^ scene)
{
    this->scene = scene;
    id = -1;
}

CONTAINER Container::container()
{
    CONTAINER result;
    result.id() = id;
    return result;
}

ITexture^ Container::Texture::get()
{
    TEXTURE texture;
    if (Valid && container().get_texture(texture))
        return gcnew ::Texture(texture);
    return nullptr;
}

int Container::ImageHeight::get()
{
    TEXTURE texture;
    int result = 0;
    if (Valid && container().get_texture(texture) && texture.valid() && texture.get_image_height(&result))
        return result;
    return 0;
}

// Faithful quirk: unlike ImageHeight this also requires the texture's image size to be readable.
int Container::ImageWidth::get()
{
    TEXTURE texture;
    IMAGE image;
    int result = 0;
    int width, height;
    if (Valid && container().get_texture(texture) && texture.valid() && texture.get_image_width(&result) && texture.get_image(image) && image.get_size(&width, &height))
        return result;
    return 0;
}

::ISceneExport::ScreenBoudingBox Container::ScreenBoudingBox::get()
{
    ::ISceneExport::ScreenBoudingBox result;
    result.Height = 0.0f;
    result.Width = 0.0f;
    result.Y = 0.0f;
    result.X = 0.0f;
    if (!Valid)
        return result;
    CPluginHost::GetScreenBoudingBox(container(), &result.X, &result.Y, &result.Width, &result.Height);
    return result;
}

IDirector^ Container::Director::get()
{
    if (!Valid)
        return nullptr;
    DIRECTOR director;
    if (container().get_director(director) && director.valid())
        return gcnew ::Director(scene, director);
    return nullptr;
}

IContainer^ Container::Parent::get()
{
    if (!Valid)
        return nullptr;
    CONTAINER node;
    node = container();
    if (node.level_up() && node.valid())
        return gcnew Container(scene, node);
    return nullptr;
}

// Faithful quirk: valid() is tested before the bound (functions[i] with i == 128 is read when
// all 128 slots are valid).
IList<String^>^ Container::FunctionPlugins::get()
{
    List<String^>^ list = nullptr;
    FUNCTION functions[128];
    list = gcnew List<String^>();
    if (container().get_functions(functions, 128))
    {
        char* type;
        for (int i = 0; functions[i].valid() && i < 128; i++)
        {
            if (functions[i].get_type(&type))
                list->Add(gcnew String(type));
        }
    }
    return list;
}

IList<IContainer^>^ Container::Children::get()
{
    List<IContainer^>^ list = nullptr;
    IContainer^ child = nullptr;
    list = gcnew List<IContainer^>();
    for (child = FirstChild; child != nullptr; child = child->NextSibling)
        list->Add(child);
    return list;
}

IContainer^ Container::NextSibling::get()
{
    if (!Valid)
        return nullptr;
    CONTAINER node;
    node = container();
    if (node.next() && node.valid())
        return gcnew Container(scene, node);
    return nullptr;
}

IContainer^ Container::FirstChild::get()
{
    if (!Valid)
        return nullptr;
    CONTAINER node;
    node = container();
    if (node.level_down() && node.valid())
        return gcnew Container(scene, node);
    return nullptr;
}

String^ Container::DynamicTextureScenePath::get()
{
    if (!Valid || Texture == nullptr || Texture->Image == nullptr)
        return nullptr;
    return Texture->Image->DynamicScenePath;
}

String^ Container::GeomPlugin::get()
{
    if (!Valid)
        return nullptr;
    char buffer[256];
    return gcnew String(CPluginHost::GetGeomPlugin(container(), buffer, 256));
}

String^ Container::GeomPath::get()
{
    if (!Valid)
        return nullptr;
    char buffer[256];
    return gcnew String(CPluginHost::GetGeomPath(container(), buffer, 256));
}

String^ Container::FontPath::get()
{
    if (!Valid)
        return nullptr;
    char buffer[256];
    return gcnew String(CPluginHost::GetFontPath(container(), buffer, 256));
}

String^ Container::ImageBlendPath::get()
{
    if (!Valid || Texture == nullptr || Texture->Image == nullptr)
        return nullptr;
    return Texture->Image->BlendPath;
}

String^ Container::ImageAlphaPath::get()
{
    if (!Valid || Texture == nullptr || Texture->Image == nullptr)
        return nullptr;
    return Texture->Image->AlphaPath;
}

String^ Container::ImagePath::get()
{
    if (!Valid || Texture == nullptr || Texture->Image == nullptr)
        return nullptr;
    return Texture->Image->Path;
}

String^ Container::Path::get()
{
    if (!Valid)
        return nullptr;
    char buffer[256];
    return gcnew String(CPluginHost::FullPath(container(), buffer, 256));
}

bool Container::Visible::get()
{
    int active = 0;
    if (container().get_active(&active) && active != 0)
        return true;
    return false;
}

bool Container::Valid::get()
{
    return container().valid() ? true : false;
}

String^ Container::Name::get()
{
    char* value = NULL;
    if (Valid && container().get_name(&value))
        return gcnew String(value);
    return nullptr;
}

// Sends a raw Viz command (the managed string goes through the vararg call, as in the original).
bool Container::SendCmd(String^ cmd)
{
    const char* answer = NULL;
    char command[256];
    _snprintf(command, 256, "%s", cmd);
    int result = EVEREST::send_command(command, &answer);
    return result == 1;
}

bool Container::HasPlugin(String^ pluginName)
{
    if (!Valid)
        return false;
    char name[256];
    return CPluginHost::HasPlugin(container(), CPluginHost::CopyString(name, 256, pluginName));
}

Object^ Container::GetPluginValue(String^ pluginName, String^ paramName)
{
    if (!Valid)
        return nullptr;
    char plugin[256];
    char param[256];
    return CPluginHost::GetPluginObject(scene, container(), CPluginHost::CopyString(plugin, 256, pluginName), CPluginHost::CopyString(param, 256, paramName));
}

bool Container::SetPluginValue(String^ pluginName, String^ paramName, Object^ value)
{
    if (!Valid)
        return false;
    char plugin[256];
    char param[256];
    return CPluginHost::SetPluginObject(container(), CPluginHost::CopyString(plugin, 256, pluginName), CPluginHost::CopyString(param, 256, paramName), value);
}

String^ Container::ToString()
{
    return Path;
}

// ================================================================== CurrentScene

CurrentScene::CurrentScene(CPluginHost* exporter, const char* savedScenePath)
{
    this->exporter = exporter;
    SCENE current;
    current.local();
    id = current.id();
    const char* name = NULL;
    current.get_name(&name);
    char path[260] = "";
    if (name != NULL && *name != '\0' && name[6] != '#')
    {
        strcpy(path, "data/scene/");
        strcat(path, name + 6);
    }
    else
    {
        strcpy(path, savedScenePath);
    }
    scenePath = gcnew String(path);
}

SCENE CurrentScene::scene()
{
    SCENE result;
    result.id() = id;
    return result;
}

// "1 MAIN*SYSTEM_GLOBALS*EDITOR_SIZE GET" -> "<width> <height>"
::ISceneExport::WindowSize CurrentScene::WindowSize::get()
{
    ::ISceneExport::WindowSize result;
    result.Height = 0;
    result.Width = 0;
    const char* answer = NULL;
    if (!EVEREST::send_command("1 MAIN*SYSTEM_GLOBALS*EDITOR_SIZE GET", &answer) || answer == NULL)
        return result;
    const char* space = strchr(answer, ' ');
    if (space == NULL)
        return result;
    result.Width = atoi(answer);
    result.Height = atoi(space);
    return result;
}

IStage^ CurrentScene::Stage::get()
{
    STAGE stage;
    if (Valid && scene().get_stage(stage))
        return gcnew ::Stage(this, stage);
    return nullptr;
}

IContainer^ CurrentScene::Root::get()
{
    CONTAINER root;
    if (Valid && scene().get_root(root))
        return gcnew Container(this, root);
    return nullptr;
}

bool CurrentScene::Valid::get()
{
    return scene().valid() ? true : false;
}

String^ CurrentScene::Name::get()
{
    const char* value = NULL;
    if (Valid && scene().get_name(&value))
        return gcnew String(value);
    return nullptr;
}

bool CurrentScene::HasPlugin(String^ pluginName)
{
    if (!Valid)
        return false;
    char name[256];
    return CPluginHost::HasPlugin(scene(), CPluginHost::CopyString(name, 256, pluginName));
}

Object^ CurrentScene::GetPluginValue(String^ pluginName, String^ paramName)
{
    if (!Valid)
        return nullptr;
    char plugin[256];
    char param[256];
    return CPluginHost::GetPluginObject(this, scene(), CPluginHost::CopyString(plugin, 256, pluginName), CPluginHost::CopyString(param, 256, paramName));
}

bool CurrentScene::SetPluginValue(String^ pluginName, String^ paramName, Object^ value)
{
    if (!Valid)
        return false;
    char plugin[256];
    char param[256];
    return CPluginHost::SetPluginObject(scene(), CPluginHost::CopyString(plugin, 256, pluginName), CPluginHost::CopyString(param, 256, paramName), value);
}

String^ CurrentScene::ToString()
{
    return Name;
}

// Container by position path "i/j/k" (1-based sibling index per level).
// Faithful quirk: Root is dereferenced without a null check.
IContainer^ CurrentScene::GetContainer(String^ path)
{
    IContainer^ container = nullptr;
    array<String^>^ parts = nullptr;
    container = Root;
    if (!container->Valid)
        return nullptr;
    parts = path->Split(L'/');
    for (int i = 0; i < parts->Length; i++)
    {
        int index = Int32::Parse(parts[i]);
        while (container != nullptr)
        {
            index--;
            if (index <= 0)
                break;
            container = container->NextSibling;
        }
        if (container != nullptr && i + 1 < parts->Length)
            container = container->FirstChild;
    }
    return container;
}

void CurrentScene::AddFile(String^ fileName)
{
    if (exporter != NULL)
    {
        char buffer[260];
        exporter->AddFile(CPluginHost::CopyString(buffer, 260, fileName));
    }
}

void CurrentScene::RemoveFile(String^ fileName)
{
    if (exporter != NULL)
    {
        char buffer[260];
        exporter->RemoveFile(CPluginHost::CopyString(buffer, 260, fileName));
    }
}

void CurrentScene::RemoveAllFiles()
{
    if (exporter != NULL)
        exporter->RemoveAllFiles();
}

void CurrentScene::Close()
{
}

// ================================================================== Scene

Scene::Scene(CPluginHost* exporter, String^ scenePath)
{
    this->exporter = exporter;
    this->scenePath = scenePath;
}

::ISceneExport::WindowSize Scene::WindowSize::get()
{
    ::ISceneExport::WindowSize result;
    result.Height = 0;
    result.Width = 0;
    const char* answer = NULL;
    if (!EVEREST::send_command("1 MAIN*SYSTEM_GLOBALS*EDITOR_SIZE GET", &answer) || answer == NULL)
        return result;
    const char* space = strchr(answer, ' ');
    if (space == NULL)
        return result;
    result.Width = atoi(answer);
    result.Height = atoi(space);
    return result;
}

// "1 SCENE*<path>*TREE*DATA GET" answers " {1 <id> ..." for the first root container.
IContainer^ Scene::Root::get()
{
    String^ command = nullptr;
    command = String::Format("1 SCENE*{0}*TREE*DATA GET", scenePath);
    char buffer[256];
    CPluginHost::CopyString(buffer, 256, command);
    const char* answer;
    if (!EVEREST::send_command(buffer, &answer) || answer == NULL)
        return nullptr;
    if (answer == NULL || answer[0] != ' ' || answer[1] != '{' || answer[2] != '1' || answer[3] != ' ')
        return nullptr;
    int id = atoi(answer + 4);
    return gcnew Container(this, id);
}

bool Scene::HasPlugin(String^ pluginName)
{
    return false;
}

Object^ Scene::GetPluginValue(String^ pluginName, String^ paramName)
{
    return nullptr;
}

bool Scene::SetPluginValue(String^ pluginName, String^ paramName, Object^ value)
{
    return false;
}

String^ Scene::ToString()
{
    return Name;
}

IContainer^ Scene::GetContainer(String^ path)
{
    IContainer^ container = nullptr;
    array<String^>^ parts = nullptr;
    container = Root;
    if (!container->Valid)
        return nullptr;
    parts = path->Split(L'/');
    for (int i = 0; i < parts->Length; i++)
    {
        int index = Int32::Parse(parts[i]);
        while (container != nullptr)
        {
            index--;
            if (index <= 0)
                break;
            container = container->NextSibling;
        }
        if (container != nullptr && i + 1 < parts->Length)
            container = container->FirstChild;
    }
    return container;
}

void Scene::AddFile(String^ fileName)
{
}

void Scene::RemoveFile(String^ fileName)
{
}

void Scene::RemoveAllFiles()
{
}

// "1 SCENE*<path> CLOSE"
void Scene::Close()
{
    String^ command = nullptr;
    command = String::Format("1 SCENE*{0} CLOSE", scenePath);
    char buffer[256];
    CPluginHost::CopyString(buffer, 256, command);
    const char* answer;
    EVEREST::send_command(buffer, &answer);
}
