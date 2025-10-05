#include "continents.hpp"
#include <vector>
#include <string>
#include <cmath>


struct Pt { double x, y; }; // x=lon, y=lat


static bool pip(const std::vector<Pt>& poly, double x, double y) {
    bool inside = false;
    size_t n = poly.size();
    for (size_t i = 0, j = n - 1; i < n; j = i++) {
        const Pt& a = poly[i];
        const Pt& b = poly[j];
        bool intersect = ((a.y > y) != (b.y > y)) &&
            (x < (b.x - a.x) * (y - a.y) / ((b.y - a.y) == 0 ? 1e-12 : (b.y - a.y)) + a.x);
        if (intersect) inside = !inside;
    }
    return inside;
}


static const std::vector<Pt> AFRICA = {
    {-18, 37},{52, 37},{52, -35},{10, -35},{-10, 0},{-18, 10}
};
static const std::vector<Pt> EUROPE = {
    {-10, 72},{40, 72},{40, 35},{-10, 35}
};
static const std::vector<Pt> ASIA = {
    {40, 77},{180, 77},{180, 5},{60, 5},{60, 25},{40, 35}
};
static const std::vector<Pt> NORTH_AMERICA = {
    {-168, 72},{-52, 72},{-52, 15},{-130, 15},{-168, 25}
};
static const std::vector<Pt> SOUTH_AMERICA = {
    {-82, 12},{-34, 12},{-52, -56},{-82, -56}
};
static const std::vector<Pt> AUSTRALIA = {
    {112, -10},{155, -10},{155, -45},{112, -45}
};
static const std::vector<Pt> ANTARCTICA = {
    {-180, -60},{180, -60},{180, -90},{-180,-90}
};

std::string continentForLonLat(double lon, double lat) {
    if (pip(EUROPE, lon, lat))         return "Europe";
    if (pip(ASIA, lon, lat))           return "Asia";
    if (pip(AFRICA, lon, lat))         return "Africa";
    if (pip(NORTH_AMERICA, lon, lat))  return "North America";
    if (pip(SOUTH_AMERICA, lon, lat))  return "South America";
    if (pip(AUSTRALIA, lon, lat))      return "Australia";
    if (pip(ANTARCTICA, lon, lat))     return "Antarctica";
    return "";
}
