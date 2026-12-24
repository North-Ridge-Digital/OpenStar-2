#pragma once
#include "videlicet/render.hpp"
#include <filesystem>
#include <string>

namespace videlicet::render {
// Texture location strings come in two shapes.
//  * "IMAGE*name": a pool element, stored in <pool>/IMAGE/name.peak.
//  * A disk path such as "c:\program files\vizrt\viz\data\externalImage\a\b.jpg", the
//    "literal disk path" branch of Imagepool::Search_for_image_file 5D1470: the engine
//    stat()s the string as given, then retries it through the nine VIZ.cfg
//    image_conv-replace/-with prefix rewrites (all empty in every reference install),
//    and only then reports "could not find image on disk" and keeps a null image.
bool is_pool_image_reference(const std::string& ref);
bool is_disk_image_reference(const std::string& ref);
// Any reference this renderer can try to resolve.
inline bool is_image_reference(const std::string& ref) {return is_pool_image_reference(ref) || is_disk_image_reference(ref);}
// Path of the file to read for `ref`. Pool references map into the pool. A disk path is
// used literally when it exists; otherwise a path under a Viz install data directory
// (`<drive>:\program files[ (x86)]\vizrt\viz\data\...`, matched case-insensitively) is
// mapped onto `pool`, which is that install's data directory on a mounted reference
// machine. This alias is a deployment substitute for the original machine's C: drive,
// not an engine feature. Throws std::runtime_error for traversal or unsupported forms.
std::filesystem::path image_reference_path(const std::filesystem::path& pool,const std::string& ref);
// Decodes a disk-path image (.jpg/.jpeg via GDI+, .tif/.tiff via the libtiff import) into
// the same bottom-row-first layout PICTUREs use. Throws std::runtime_error on failure.
Image decode_image_file(const std::filesystem::path& path);
// Decodes whatever image_reference_path names, by reference kind.
Image decode_image_reference(const std::filesystem::path& pool,const std::string& ref);
}
