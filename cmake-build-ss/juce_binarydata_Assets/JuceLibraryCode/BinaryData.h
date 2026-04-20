/* =========================================================================================

   This is an auto-generated file: Any edits you make may be overwritten!

*/

#pragma once

namespace BinaryData
{
    extern const char*   back_png;
    const int            back_pngSize = 229725;

    extern const char*   iconx_png;
    const int            iconx_pngSize = 744810;

    extern const char*   log_png;
    const int            log_pngSize = 1418398;

    extern const char*   pet_png;
    const int            pet_pngSize = 512478;

    extern const char*   electrode_registry_json;
    const int            electrode_registry_jsonSize = 116642;

    extern const char*   pro_ttf;
    const int            pro_ttfSize = 66080;

    // Number of elements in the namedResourceList and originalFileNames arrays.
    const int namedResourceListSize = 6;

    // Points to the start of a list of resource names.
    extern const char* namedResourceList[];

    // Points to the start of a list of resource filenames.
    extern const char* originalFilenames[];

    // If you provide the name of one of the binary resource variables above, this function will
    // return the corresponding data and its size (or a null pointer if the name isn't found).
    const char* getNamedResource (const char* resourceNameUTF8, int& dataSizeInBytes);

    // If you provide the name of one of the binary resource variables above, this function will
    // return the corresponding original, non-mangled filename (or a null pointer if the name isn't found).
    const char* getNamedResourceOriginalFilename (const char* resourceNameUTF8);
}
