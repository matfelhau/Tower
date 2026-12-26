// GEAR PÅ FIGUREN: leser assets/gear (pakket i gear.bin) og legger lagene sammen til et vanlig ark for helten.
// Lagene ligger pakket i minnet og pakkes bare ut når noen bytter gear. Formatet står i tools/pixel/GEAR.md.
#pragma once
#include "TowerCore.h"

namespace tower
{
class GearLook
{
public:
	/** data er hele gear.bin. Kopieres ikke, så den må leve like lenge som denne. */
	bool load(const u8* data, size_t size);
	bool has(const std::string& layer) const { return layers.count(layer) > 0; }
	/** Lager arket til en helt. base er heltens vanlige ark, og gir bevegelsene. worn er navn på lag, det samme som Item::icon(), for eksempel "warrior_helm_epic".
	    Gear som er felles for heltene, heter "alle_belt_rare". Våpen, hode, bryst og føtter uten gear får "common", som er klærne helten alltid har hatt. Er noe galt, svarer den false og out er uendret. */
	bool dress(const std::string& hero, const Sheet& base, const std::vector<std::string>& worn, Sheet& out) const;
	/** Det store bildet av helten i Character: seks bilder, i samme rekkefølge som heltens seks i arket «portrett». large er samme bilde halvannen gang så stort, tegnet for seg. */
	bool portrait(const std::string& hero, const std::vector<std::string>& worn, Sheet& out, bool large = false) const;

private:
	bool build(const std::string& before, const std::string& hero, size_t shots, const std::vector<std::string>& worn, Sheet& s) const;
	struct Shot { int w, h, ox, oy; };
	struct Layer { std::vector<Shot> shots; const u8* data = nullptr; size_t packed = 0, size = 0; };
	std::map<std::string, Layer> layers;
};
/** Pakker ut deflate (RFC 1951). out må ha riktig størrelse på forhånd. */
bool inflate(const u8* data, size_t size, std::vector<u8>& out);
}
