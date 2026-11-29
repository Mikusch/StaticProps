#ifndef _INCLUDE_STATICPROPS_EXTENSION_H_
#define _INCLUDE_STATICPROPS_EXTENSION_H_

#include "smsdk_ext.h"

class IStaticPropMgrServer;
class IVModelInfo;

class CStaticPropsExt : public SDKExtension
{
public:
	bool SDK_OnLoad(char *error, size_t maxlen, bool late) override;

#if defined SMEXT_CONF_METAMOD
	bool SDK_OnMetamodLoad(ISmmAPI *ismm, char *error, size_t maxlen, bool late) override;
#endif
};

extern CStaticPropsExt g_StaticPropsExt;

extern IStaticPropMgrServer *g_pStaticPropMgr;
extern IVModelInfo *g_pModelInfo;

#endif // _INCLUDE_STATICPROPS_EXTENSION_H_
