#include "stdafx.h"
#include "../Sources/Components/ExceptionEx.h"
#include "../Sources/Components/Parameters.h"
#include "../Sources/Components/Secret.h"
#include "../Sources/Components/Settings.h"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <stdexcept>

namespace
{
void Require(bool condition, const char* message)
{
    if (!condition)
        throw std::runtime_error(message);
}

class TemporaryFile
{
public:
    TemporaryFile()
    {
        char directory[MAX_PATH];
        const DWORD length = GetTempPathA(_countof(directory), directory);
        Require(length != 0 && length < _countof(directory), "GetTempPath failed");
        Require(GetTempFileNameA(directory, "wpg", 0, path) != 0, "GetTempFileName failed");
    }

    ~TemporaryFile() { DeleteFileA(path); }
    TemporaryFile(const TemporaryFile&) = delete;
    TemporaryFile& operator=(const TemporaryFile&) = delete;
    char path[MAX_PATH];
};

void TestXmlRoundtrip()
{
    TemporaryFile file;
    CXmlSettings writer;
    writer.CreateInstance();
    writer.Init();
    writer.WriteParameter("file", "one & <two>");
    writer.WriteParameterEx("SITE", "head & tail");
    writer.WriteParameterEx("GROUP", "QA");
    writer.Save(file.path);

    CXmlSettings reader;
    reader.CreateInstance();
    reader.Load(file.path);
    CString name, value;
    reader.GetParameter("/configuration/file", value);
    Require(value == "one & <two>", "XML file roundtrip lost escaped text");
    reader.GetParameter("/configuration/missing", value);
    Require(value == "one & <two>", "missing XML node overwrote the caller's default");

    reader.LoadXml(writer.GetXml());
    int count = 0;
    reader.GetParameterList("/configuration/script-variable", count);
    Require(count == 2, "script variables not found after in-memory roundtrip");
    reader.GetParameter(0, name, value);
    Require(name == "SITE" && value == "head & tail", "first script variable was not preserved");
    reader.GetParameter(1, name, value);
    Require(name == "GROUP" && value == "QA", "second script variable was not preserved");

    std::ofstream invalid(file.path, std::ios::trunc);
    invalid << "<configuration><file></configuration>";
    invalid.close();
    Require(static_cast<bool>(invalid), "could not write malformed XML fixture");
    try
    {
        reader.Load(file.path);
    }
    catch (CExceptionEx* error)
    {
        error->Delete();
        return;
    }
    throw std::runtime_error("malformed settings XML was accepted");
}

void TestSettingsImport(const char* fixture)
{
    CSecret settings;
    settings.Import(fixture);
    Require(settings.m_strScriptFile == "demo & test\\wpkg.js", "script path mismatch");
    Require(settings.m_bNetUseMachineAccount, "machine account option was not read");
    Require(settings.m_strScriptParameters == "/synchronize /quiet", "script arguments mismatch");
    Require(!settings.m_bSilent, "silent option mismatch");
    Require(settings.m_dwLogonDelay == 5, "logon delay mismatch");
    Require(settings.m_dwServerPingTimeout == 17, "server timeout mismatch");
    Require(settings.m_dwServerPingScriptTimeout == 3, "missing timeout lost its default");
    Require(!settings.m_bRunOnShutdown && settings.m_dwShutdownDelay == 10,
            "missing shutdown options lost their defaults");
    Require(settings.m_dwPriority == ABOVE_NORMAL_PRIORITY_CLASS &&
            settings.FormatPriority() == "above-normal", "priority conversion mismatch");
    const CStringArray& variables = settings.m_strVarArray;
    Require(variables.GetSize() == 4 && variables[0] == "SITE" && variables[1] == "A & B" &&
            variables[2] == "GROUP" && variables[3] == "QA", "script variable import mismatch");
}

void TestParameters()
{
    CParameters parameters;
    parameters.SetCommandLine("--settingsfile=example.xml --export=other.xml");
    parameters.Compute();
    Require(parameters.GetParameter("SETTINGSFILE") == "example.xml", "settingsfile argument mismatch");
    Require(parameters.GetParameter("export") == "other.xml", "export argument mismatch");
    Require(parameters.GetParameter("import").IsEmpty(), "missing argument was not empty");
}

void TestUnconfigured()
{
    Require(CSettings::GetAppPath().IsEmpty(), "expected a clean machine without a configured WPKG path");
    Require(CSettings::GetLogoPath().IsEmpty(), "missing app path must not resolve to a file");
    CString machines("unchanged");
    CSettings::LoadMachines(machines);
    Require(machines == "unchanged", "unconfigured machine list unexpectedly loaded data");
}
}

int main(int argc, char* argv[])
{
    if (!AfxWinInit(GetModuleHandle(nullptr), nullptr, GetCommandLine(), 0) || argc != 2)
        return 2;
    if (FAILED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED)))
        return 2;

    int result = 1;
    try
    {
        if (std::strcmp(argv[1], "--unconfigured") == 0)
            TestUnconfigured();
        else
        {
            TestXmlRoundtrip();
            TestSettingsImport(argv[1]);
            TestParameters();
        }
        result = 0;
    }
    catch (const std::exception& error)
    {
        std::fprintf(stderr, "%s\n", error.what());
    }
    catch (const _com_error& error)
    {
        std::fprintf(stderr, "COM failure: 0x%08lx\n", static_cast<unsigned long>(error.Error()));
    }
    catch (CException* error)
    {
        char message[1024] = {};
        error->GetErrorMessage(message, _countof(message));
        std::fprintf(stderr, "MFC failure: %s\n", message);
        error->Delete();
    }
    CoUninitialize();
    return result;
}
