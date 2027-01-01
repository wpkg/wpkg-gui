#include "stdafx.h"
#include ".\xmlsettings.h"
#include ".\exceptionex.h"
#include "atlenc.h"



#define KEY_LENGTH 40

static BYTE key[] = {
    0x50,
    0xF7,
    0x82,
    0x69,
    0xEA,
    0x2D,
    0xDD,
    0x2D,
    0x6A,
    0xB4,
    0x33,
    0x8F,
    0xD5,
    0xC7,
    0x90,
    0x9C,
    0x22,
    0x95,
    0x61,
    0xE5,
    0x65,
    0xF6,
    0xB0,
    0x4B,
    0x94,
    0x47,
    0xB0,
    0xBD,
    0x73,
    0x58,
    0x56,
    0x87,
    0x79,
    0x7B,
    0xE6,
    0xB0,
    0xD2,
    0x20,
    0x28,
	0xE1
};

CString CXmlSettings::Crypt(CString str)
{
	char* buffer;
	buffer = str.GetBuffer(1024);
	int length = str.GetLength();
	char destination[1024];
	int destinationLength = 1024;

	

	int idx = 0;

	for (int i = 0; i < length; i++)
    {
        buffer[i] ^= key[idx];
        idx++;
        if (idx > KEY_LENGTH - 1)
            idx = 0;
    }
 
	
	Base64Encode((BYTE*)buffer,length,destination,&destinationLength);

	if(destinationLength<1024)
		destination[destinationLength] = 0;

 	CString strResult(destination);

	return  strResult;
}

CString CXmlSettings::Decrypt(CString str)
{
	char* buffer;
	buffer = str.GetBuffer(1024);
	char destination[1024];
	int destinationLength = 1024;
	int length = str.GetLength();

	Base64Decode(buffer,length,(BYTE*)destination,&destinationLength);

	int idx = 0;

	for (int i = 0; i < destinationLength; i++)
    {
        destination[i] ^= key[idx];
        idx++;
        if (idx > KEY_LENGTH - 1)
            idx = 0;
    }

	if(destinationLength<1024)
		destination[destinationLength] = 0;

 	CString strResult(destination);

	return  strResult;
}



           
CXmlSettings::CXmlSettings(void)
{
	
}

CXmlSettings::~CXmlSettings(void)
{
}

void CXmlSettings::CreateInstance(void)
{
#if _MSC_VER >= 1910
	HRESULT hr = m_plDomDocument.CreateInstance(WpkgMsxml::CLSID_DOMDocument60);
#else
	HRESULT hr = m_plDomDocument.CreateInstance(WpkgMsxml::CLSID_DOMDocument);
#endif
	if (FAILED(hr))
		throw _com_error(hr);

	m_plDomDocument->async = VARIANT_FALSE;
}

void CXmlSettings::GetParameter(CString paramName, CString& paramValue)
{
	_bstr_t bstrParamName((LPCTSTR)paramName);
	WpkgMsxml::IXMLDOMNodePtr node = m_plDomDocument->selectSingleNode(bstrParamName);
	if(node!=NULL)
	{
		CString str((char*)node->text);
		paramValue = str;
	}

}

void CXmlSettings::GetParameterList(CString paramName, int& count)
{
	_bstr_t bstrParamName((LPCTSTR)paramName);
	
	m_pNodeList = m_plDomDocument->selectNodes(bstrParamName);
	if(m_pNodeList!=NULL)
		count = m_pNodeList->length;
	else
		count = 0;
}

void CXmlSettings::GetParameter(int index, CString& paramName, CString& paramValue)
{
	WpkgMsxml::IXMLDOMNodePtr pChild = m_pNodeList->item[index];

	paramName = (char*)pChild->attributes->item[0]->text;
	paramValue = (char*)pChild->text;
}

void CXmlSettings::LoadXml(CString xml)
{
	m_plDomDocument->loadXML(_bstr_t((LPCTSTR)xml));
}

CString CXmlSettings::GetXml()
{
	CString str(m_plDomDocument->xml.GetBSTR());
	return str;
}

void CXmlSettings::Load(CString fileName)
{
	_variant_t source((LPCTSTR)fileName);
	if (m_plDomDocument->load(source) == VARIANT_FALSE)
	{
		_bstr_t lastErrorInfo = m_plDomDocument->parseError->reason;
		CString str;
		CString err(lastErrorInfo.GetBSTR());
		str.Format("Invalid configuration file.: %s", (LPCTSTR)err);
		CExceptionEx::ThrowError(str);
	}
}

void CXmlSettings::Save(CString fileName)
{
	m_plDomDocument->save(_variant_t((LPCTSTR)fileName));
}

void CXmlSettings::Init()
{
	_bstr_t bstrConfiguration=(_bstr_t)(LPCTSTR)"configuration";
	WpkgMsxml::IXMLDOMProcessingInstructionPtr pi = m_plDomDocument->createProcessingInstruction("xml", "version=\"1.0\" encoding=\"UTF-8\"");
	m_plDomDocument->appendChild(pi); 
	WpkgMsxml::IXMLDOMElementPtr pElement = m_plDomDocument->createElement(bstrConfiguration);
	m_pConfigurationNode = m_plDomDocument->appendChild(pElement);
}

void CXmlSettings::WriteParameter(CString paramName, CString paramValue)
{
	WpkgMsxml::IXMLDOMNodePtr pNode;
	WpkgMsxml::IXMLDOMElementPtr pElement;

	_bstr_t bstrParamName=(_bstr_t)(LPCTSTR)paramName;
	pElement = m_plDomDocument->createElement(bstrParamName);
	pNode = m_pConfigurationNode->appendChild(pElement);

	_bstr_t bstrParamValue=(_bstr_t)(LPCTSTR)paramValue;
	WpkgMsxml::IXMLDOMTextPtr pText = m_plDomDocument->createTextNode(bstrParamValue);
	pNode->appendChild(pText);

}

void CXmlSettings::WriteParameterEx(CString paramName, CString paramValue)
{
	WpkgMsxml::IXMLDOMNodePtr pNode;
	WpkgMsxml::IXMLDOMElementPtr pElement;
	WpkgMsxml::IXMLDOMAttributePtr pNewAttr;
	WpkgMsxml::IXMLDOMTextPtr pText;

	_bstr_t bstrNode = (_bstr_t)(LPCTSTR)"script-variable";
	pElement = m_plDomDocument->createElement(bstrNode);
	pNode = m_pConfigurationNode->appendChild(pElement);

	_bstr_t bstrAttrName = (_bstr_t)(LPCTSTR)"name";

	pNewAttr = m_plDomDocument->createAttribute(bstrAttrName);
	_bstr_t bstrAttrValue = (LPCTSTR)paramName;
	pNewAttr->PutnodeValue((_variant_t)bstrAttrValue);
	
	pNode->attributes->setNamedItem(pNewAttr);
	

	_bstr_t bstrParamValue=(_bstr_t)(LPCTSTR)paramValue;
	pText = m_plDomDocument->createTextNode(bstrParamValue);
	pNode->appendChild(pText);
	
}

