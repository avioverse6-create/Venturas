#include "CityLayout.h"
namespace venturas {
void CityLayout::generateMediumDistrict(){
    // Desert-only blockout. Do not substitute primitive/low-poly buildings:
    // real SA-MP DFF/TXD objects are being integrated as the next asset step.
    // Keep this scene empty so no placeholder city geometry is rendered.
    elements_.clear();
}
}
