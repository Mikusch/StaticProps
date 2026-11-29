#include "extension.h"
#include "natives.h"

#include <IStaticPropMgr.h>
#include <ivmodelinfo.h>

CStaticPropsExt g_StaticPropsExt;
SMEXT_LINK(&g_StaticPropsExt);

IStaticPropMgrServer *g_pStaticPropMgr = nullptr;
IVModelInfo *g_pModelInfo = nullptr;

bool CStaticPropsExt::SDK_OnLoad(char *error, size_t maxlen, bool late)
{
	sharesys->AddNatives(myself, staticprops::g_Natives);
	sharesys->RegisterLibrary(myself, "staticprops");

	return true;
}

#if defined SMEXT_CONF_METAMOD
bool CStaticPropsExt::SDK_OnMetamodLoad(ISmmAPI *ismm, char *error, size_t maxlen, bool late)
{
	GET_V_IFACE_CURRENT(GetEngineFactory, g_pStaticPropMgr, IStaticPropMgrServer, INTERFACEVERSION_STATICPROPMGR_SERVER);
	GET_V_IFACE_CURRENT(GetEngineFactory, g_pModelInfo, IVModelInfo, VMODELINFO_SERVER_INTERFACE_VERSION);

	return true;
}
#endif
