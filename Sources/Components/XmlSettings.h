#pragma once

#if _MSC_VER >= 1910
#import <msxml6.dll> named_guids rename_namespace("WpkgMsxml")
#else
// Preserve the original Visual Studio 2008 project path.
#import <msxml.dll> named_guids rename_namespace("WpkgMsxml")
#endif

class CXmlSettings
{
public:
	static CString Crypt(CString str);
	static  CString Decrypt(CString str);

	CXmlSettings(void);
	virtual ~CXmlSettings(void);
private:
	WpkgMsxml::IXMLDOMDocumentPtr m_plDomDocument;
	WpkgMsxml::IXMLDOMNodeListPtr m_pNodeList;
	WpkgMsxml::IXMLDOMNodePtr m_pConfigurationNode;
public:
	void LoadXml(CString xml);
	CString GetXml();

	void CreateInstance(void);
	void GetParameter(CString paramName, CString& paramValue);
	void Load(CString fileName);
	void GetParameterList(CString paramName, int& count);
	void GetParameter(int index, CString& paramName, CString& paramValue);

	void Save(CString fileName);
	void Init();
	void WriteParameter(CString paramName, CString paramValue);
	void WriteParameterEx(CString paramName, CString paramValue);
	
	
};
