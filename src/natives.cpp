#include "natives.h"
#include "extension.h"

#include <ICollideable.h>
#include <IStaticPropMgr.h>
#include <ivmodelinfo.h>
#include <mathlib/mathlib.h>

#if defined _WIN32
#include <tier0/memalloc.h>
#endif

namespace staticprops {

namespace {

#if defined _WIN32
// The engine grows the list with g_pMemAlloc, not this module's CRT heap.
template <class T>
class CUtlMemoryEngineAlloc : public CUtlMemory<T>
{
public:
	using CUtlMemory<T>::CUtlMemory;

	~CUtlMemoryEngineAlloc() { Purge(); }

	void Purge()
	{
		if (!this->IsExternallyAllocated() && this->m_pMemory)
		{
			g_pMemAlloc->Free(this->m_pMemory);
			this->m_pMemory = nullptr;
		}
		this->m_nAllocationCount = 0;
	}
};

using StaticPropList = CUtlVector<ICollideable *, CUtlMemoryEngineAlloc<ICollideable *>>;
#else
using StaticPropList = CUtlVector<ICollideable *>;
#endif

// Refetched on every call, the engine frees the props on map change.
const StaticPropList &FetchStaticProps()
{
	static StaticPropList props;
	props.RemoveAll();
	g_pStaticPropMgr->GetAllStaticProps(reinterpret_cast<CUtlVector<ICollideable *> *>(&props));
	return props;
}

ICollideable *FindProp(cell_t index)
{
	const StaticPropList &props = FetchStaticProps();
	return props.IsValidIndex(index) ? props[index] : nullptr;
}

Vector ReadVector(IPluginContext *pContext, cell_t addr)
{
	cell_t *vec;
	pContext->LocalToPhysAddr(addr, &vec);
	return Vector(sp_ctof(vec[0]), sp_ctof(vec[1]), sp_ctof(vec[2]));
}

template <class V>
void WriteVector(IPluginContext *pContext, cell_t addr, const V &value)
{
	cell_t *vec;
	pContext->LocalToPhysAddr(addr, &vec);
	vec[0] = sp_ftoc(value.x);
	vec[1] = sp_ftoc(value.y);
	vec[2] = sp_ftoc(value.z);
}

void WriteCell(IPluginContext *pContext, cell_t addr, cell_t value)
{
	cell_t *cell;
	pContext->LocalToPhysAddr(addr, &cell);
	*cell = value;
}

// StringToLocalUTF8 reads and can write before the buffer when maxlen is 1.
void WriteLocalString(IPluginContext *pContext, cell_t addr, cell_t maxlen, const char *source)
{
	if (maxlen > 1)
	{
		pContext->StringToLocalUTF8(addr, maxlen, source, nullptr);
	}
	else if (maxlen == 1)
	{
		char *dest;
		if (pContext->LocalToString(addr, &dest) == SP_ERROR_NONE)
			*dest = '\0';
	}
}

void WorldBounds(ICollideable *prop, Vector &mins, Vector &maxs)
{
	matrix3x4_t transform;
	AngleMatrix(prop->GetCollisionAngles(), prop->GetCollisionOrigin(), transform);
	TransformAABB(transform, prop->OBBMins(), prop->OBBMaxs(), mins, maxs);
}

bool BoxesOverlap(const Vector &mins1, const Vector &maxs1, const Vector &mins2, const Vector &maxs2)
{
	return mins1.x <= maxs2.x && mins2.x <= maxs1.x
		&& mins1.y <= maxs2.y && mins2.y <= maxs1.y
		&& mins1.z <= maxs2.z && mins2.z <= maxs1.z;
}

// native int StaticProp_GetCount();
cell_t Native_GetCount(IPluginContext *pContext, const cell_t *params)
{
	return FetchStaticProps().Count();
}

// native int StaticProp_FindInBox(int[] props, int maxProps, const float mins[3], const float maxs[3]);
cell_t Native_FindInBox(IPluginContext *pContext, const cell_t *params)
{
	cell_t *out;
	pContext->LocalToPhysAddr(params[1], &out);

	const Vector mins = ReadVector(pContext, params[3]);
	const Vector maxs = ReadVector(pContext, params[4]);

	const StaticPropList &props = FetchStaticProps();
	cell_t found = 0;
	for (int i = 0; i < props.Count() && found < params[2]; ++i)
	{
		Vector prop_mins, prop_maxs;
		WorldBounds(props[i], prop_mins, prop_maxs);
		if (BoxesOverlap(mins, maxs, prop_mins, prop_maxs))
			out[found++] = i;
	}
	return found;
}

// native bool StaticProp_GetOBBBounds(int index, float mins[3], float maxs[3]);
cell_t Native_GetOBBBounds(IPluginContext *pContext, const cell_t *params)
{
	ICollideable *prop = FindProp(params[1]);
	if (!prop)
		return false;

	WriteVector(pContext, params[2], prop->OBBMins());
	WriteVector(pContext, params[3], prop->OBBMaxs());
	return true;
}

// native bool StaticProp_GetWorldSpaceBounds(int index, float mins[3], float maxs[3]);
cell_t Native_GetWorldSpaceBounds(IPluginContext *pContext, const cell_t *params)
{
	ICollideable *prop = FindProp(params[1]);
	if (!prop)
		return false;

	Vector mins, maxs;
	prop->WorldSpaceSurroundingBounds(&mins, &maxs);
	WriteVector(pContext, params[2], mins);
	WriteVector(pContext, params[3], maxs);
	return true;
}

// native bool StaticProp_GetOrigin(int index, float origin[3]);
cell_t Native_GetOrigin(IPluginContext *pContext, const cell_t *params)
{
	ICollideable *prop = FindProp(params[1]);
	if (!prop)
		return false;

	WriteVector(pContext, params[2], prop->GetCollisionOrigin());
	return true;
}

// native bool StaticProp_GetAngles(int index, float angles[3]);
cell_t Native_GetAngles(IPluginContext *pContext, const cell_t *params)
{
	ICollideable *prop = FindProp(params[1]);
	if (!prop)
		return false;

	WriteVector(pContext, params[2], prop->GetCollisionAngles());
	return true;
}

// native bool StaticProp_GetSolidType(int index, SolidType_t &type);
cell_t Native_GetSolidType(IPluginContext *pContext, const cell_t *params)
{
	ICollideable *prop = FindProp(params[1]);
	if (!prop)
		return false;

	WriteCell(pContext, params[2], prop->GetSolid());
	return true;
}

// native bool StaticProp_GetSolidFlags(int index, SolidFlags_t &flags);
cell_t Native_GetSolidFlags(IPluginContext *pContext, const cell_t *params)
{
	ICollideable *prop = FindProp(params[1]);
	if (!prop)
		return false;

	WriteCell(pContext, params[2], prop->GetSolidFlags());
	return true;
}

// native bool StaticProp_GetCollisionGroup(int index, Collision_Group_t &group);
cell_t Native_GetCollisionGroup(IPluginContext *pContext, const cell_t *params)
{
	ICollideable *prop = FindProp(params[1]);
	if (!prop)
		return false;

	WriteCell(pContext, params[2], prop->GetCollisionGroup());
	return true;
}

// native bool StaticProp_GetModelName(int index, char[] buffer, int maxlen);
cell_t Native_GetModelName(IPluginContext *pContext, const cell_t *params)
{
	ICollideable *prop = FindProp(params[1]);
	if (!prop)
		return false;

	const model_t *model = prop->GetCollisionModel();
	if (!model)
		return false;

	const char *name = g_pModelInfo->GetModelName(model);
	WriteLocalString(pContext, params[2], params[3], name ? name : "");
	return true;
}

} // namespace

const sp_nativeinfo_t g_Natives[] =
{
	// Static props
	{ "StaticProp_GetCount",                    Native_GetCount },
	{ "StaticProp_FindInBox",                   Native_FindInBox },
	{ "StaticProp_GetOBBBounds",                Native_GetOBBBounds },
	{ "StaticProp_GetWorldSpaceBounds",         Native_GetWorldSpaceBounds },
	{ "StaticProp_GetOrigin",                   Native_GetOrigin },
	{ "StaticProp_GetAngles",                   Native_GetAngles },
	{ "StaticProp_GetSolidType",                Native_GetSolidType },
	{ "StaticProp_GetSolidFlags",               Native_GetSolidFlags },
	{ "StaticProp_GetCollisionGroup",           Native_GetCollisionGroup },
	{ "StaticProp_GetModelName",                Native_GetModelName },

	// Deprecated
	{ "GetTotalNumberOfStaticProps",            Native_GetCount },
	{ "GetIndexesOfStaticPropsOverlappingAABB", Native_FindInBox },

	{ nullptr,                                  nullptr },
};

} // namespace staticprops
