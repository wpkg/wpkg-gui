#include "StdAfx.h"
#include "Settings.h"

CSettings::CSettings(void)
{
}

CSettings::~CSettings(void)
{
}

CString CSettings::GetAppPath(void)
{
	CRegKey key;
	if (key.Open(HKEY_LOCAL_MACHINE, "SOFTWARE\\WPKG.ORG\\Settings", KEY_QUERY_VALUE) != ERROR_SUCCESS)
		return CString();

	char value[1024] = {};
	ULONG size = _countof(value);
	if (key.QueryStringValue("Path", value, &size) != ERROR_SUCCESS ||
		size == 0 || size > _countof(value) || value[size - 1] != '\0')
		return CString();

	return CString(value);
}

static CString GetAppFilePath(LPCTSTR fileName)
{
	CString path = CSettings::GetAppPath();
	if (path.IsEmpty())
		return path;

	if (path.Right(1) != '\\')
		path += '\\';
	return path + fileName;
}

void CSettings::LoadMachines(CString& strMachines)
{
	CString str = GetAppFilePath("machines.txt");
	if (str.IsEmpty())
		return;
	CStdioFile f;
	if(f.Open(str,CFile::modeRead|CFile::typeText))
	{
		ULONGLONG size = f.GetLength();
		char* buffer = strMachines.GetBufferSetLength(size);
		f.Read(buffer,size);
		strMachines.ReleaseBuffer();
		f.Close();
	}
}

void CSettings::SaveMachines(CString strMachines)
{
	CString str = GetAppFilePath("machines.txt");
	if (str.IsEmpty())
		return;
	CStdioFile f;
	if(f.Open(str,CFile::modeCreate|CFile::modeWrite|CFile::typeText))
	{
		
		char* buffer = strMachines.GetBuffer();
		f.Write(buffer,strMachines.GetLength()+1);
		strMachines.ReleaseBuffer();
		f.Close();
	}
}

void CSettings::SaveLogo(CString strLogo)
{
	CString str = GetLogoPath();
	if (str.IsEmpty())
		return;

	if(strLogo.IsEmpty())
	{
		try
		{
			CFile::Remove(str);
		}
		catch(CException* e)
		{
			e->Delete();
		}

	}
	else
	{
		CImage img;
		img.Load(strLogo);
		img.Save(str,Gdiplus::ImageFormatPNG);
	}
}


CString CSettings::GetLogoPath()
{
	return GetAppFilePath("WPKGMessageLogo.png");
}