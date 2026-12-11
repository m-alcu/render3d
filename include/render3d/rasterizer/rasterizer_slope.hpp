#pragma once


namespace render3d {
template<typename vertex>
class Slope
{
   vertex begin, step;

public:
   Slope() {}
   Slope(vertex from, vertex to, int num_steps)
   {
       // Horizontal edges (num_steps == 0) are never stepped: use a zero step
       // instead of dividing by zero (inf would overflow the int coordinates).
       float inv_step = num_steps > 0 ? 1.f / num_steps : 0.f;
       begin = from;                   // Begin here
       step = (to - from) * inv_step; // Stepsize = (end-begin) / num_steps
   }
   vertex get() const { return begin; }
   int getx() const { return begin.p_x >> 16; }
   void down() { begin.vraster(step); }
};

}  // namespace render3d
