// Include inside namespace rl, after detail::obstacle. Requires the standard
// headers algorithm, array, cmath, cstddef, cstdint and vector in FlightCore.h.
// One immutable mesh per level. Replace it only between simulation ticks.
namespace scan_detail {
using Index = std::uint32_t;
struct Triangle {
    Vec3 a,b,c;
    Index source;
};
struct Node {
    Vec3 lo,hi;
    Index first, count, right;
};
inline Vec3 diff(const Vec3& a,const Vec3& b) {
    return {a[0]-b[0],a[1]-b[1],a[2]-b[2]};
}
inline double dot(const Vec3& a,const Vec3& b) {
    return a[0]*b[0]+a[1]*b[1]+a[2]*b[2];
}
inline Vec3 cross(const Vec3& a,const Vec3& b) {
    return {a[1]*b[2]-a[2]*b[1],a[2]*b[0]-a[0]*b[2],a[0]*b[1]-a[1]*b[0]};
}
inline Vec3 mul(const Vec3& v,double k) {
    return {v[0]*k,v[1]*k,v[2]*k};
}
inline double norm2(const Vec3& v) { return dot(v,v); }
inline Vec3 fromSegment(const Vec3& pa,const Vec3& edge) {
    const double len2=norm2(edge);
    if(len2==0) return pa;
    return diff(pa,mul(edge,detail::bound(dot(pa,edge)/len2,0,1)));
}
// Return the vector from the closest surface point to the sphere centre.
// Test both windings and every boundary feature, including a vertex shared
// by several triangles. No signed-volume assumptions for open scans.
inline Vec3 separation(const Triangle& t,const Vec3& p,const Vec3& normal) {
    const Vec3 pa=diff(p,t.a), pb=diff(p,t.b), pc=diff(p,t.c);
    const Vec3 ab=diff(t.b,t.a), bc=diff(t.c,t.b), ca=diff(t.a,t.c);
    if(dot(cross(ab,pa),normal)>=0 && dot(cross(bc,pb),normal)>=0 &&
       dot(cross(ca,pc),normal)>=0)
        return mul(normal,dot(pa,normal)/norm2(normal));
    const Vec3 x=fromSegment(pa,ab), y=fromSegment(pb,bc), z=fromSegment(pc,ca);
    const Vec3& best=norm2(x)<=norm2(y)?x:y;
    return norm2(z)<norm2(best)?z:best;
}

struct Nearest {
    double distance2;
    Index source;
    Vec3 offset{}, face{};
};

struct Mesh {
    std::vector<Triangle> tris;
    std::vector<Node> nodes;

    // Median partition keeps the tree balanced even for flat scans and
    // repeated centroids. Child one immediately follows its parent.
    Index build(Index first,Index count) {
        const Index id=static_cast<Index>(nodes.size());
        Node n{tris[first].a,tris[first].a,first,count,0};
        Vec3 cmin{},cmax{};
        for(Index i=first;i<first+count;++i) {
            const Triangle& t=tris[i];
            for(int k=0;k<3;++k) {
                n.lo[k]=detail::lower(n.lo[k],detail::lower(t.a[k],detail::lower(t.b[k],t.c[k])));
                n.hi[k]=detail::higher(n.hi[k],detail::higher(t.a[k],detail::higher(t.b[k],t.c[k])));
                const double c=t.a[k]+t.b[k]+t.c[k];
                if(i==first) cmin[k]=cmax[k]=c;
                else { cmin[k]=detail::lower(cmin[k],c); cmax[k]=detail::higher(cmax[k],c); }
            }
        }
        nodes.push_back(n);
        if(count>8) {
            const Vec3 span=diff(cmax,cmin);
            int axis=span[0]>=span[1]?0:1;
            if(span[2]>span[axis]) axis=2;
            const Index half=count/2;
            auto it=tris.begin()+first;
            std::nth_element(it,it+half,it+count,[axis](const Triangle& l,const Triangle& r){
                const double a=l.a[axis]+l.b[axis]+l.c[axis];
                const double b=r.a[axis]+r.b[axis]+r.c[axis];
                return a==b?l.source<r.source:a<b;
            });
            build(first,half);
            const Index right=build(first+half,count-half);
            nodes[id].count=0;
            nodes[id].right=right;
        }
        return id;
    }
    double lowerBound(Index id,const Vec3& p) const {
        const Node& node=nodes[id];
        double sum=0;
        for(int k=0;k<3;++k) {
            const double d=p[k]-detail::bound(p[k],node.lo[k],node.hi[k]);
            sum+=d*d;
        }
        return sum;
    }
    void visit(Index id,const Vec3& p,Nearest& best) const {
        const Node& n=nodes[id];
        if(!n.count) {
            const Index left=id+1;
            const double l=lowerBound(left,p),r=lowerBound(n.right,p);
            // Roundoff margin for a point exactly on a shared feature.
            if(l<=r) {
                if(l<=best.distance2+1e-14) visit(left,p,best);
                if(r<=best.distance2+1e-14) visit(n.right,p,best);
            } else {
                if(r<=best.distance2+1e-14) visit(n.right,p,best);
                if(l<=best.distance2+1e-14) visit(left,p,best);
            }
            return;
        }
        for(Index i=n.first;i<n.first+n.count;++i) {
            const Triangle& t=tris[i];
            const Vec3 face=cross(diff(t.b,t.a),diff(t.c,t.a));
            const Vec3 offset=separation(t,p,face);
            const double d2=norm2(offset);
            if(d2<best.distance2 || (d2==best.distance2 && t.source<best.source))
                best={d2,t.source,offset,face};
        }
    }
};
inline Mesh world;
} // namespace scan_detail

// The caller may release its float buffer immediately after this function.
// Passing zero clears the previous level. Invalid input leaves no stale walls.
inline bool loadScan(const float* flat,std::size_t count) {
    auto& mesh=scan_detail::world;
    mesh={};
    if(count==0) return true;
    if(!flat || count%9 || count/9>0x7fffffffU) return false;
    mesh.tris.reserve(count/9);
    for(std::size_t i=0;i<count;i+=9) {
        const float* f=flat+i;
        for(int k=0;k<9;++k) if(!std::isfinite(f[k])) { mesh={}; return false; }
        const Vec3 a{f[0],f[1],f[2]}, b{f[3],f[4],f[5]}, c{f[6],f[7],f[8]};
        const Vec3 face=scan_detail::cross(scan_detail::diff(b,a),scan_detail::diff(c,a));
        if(scan_detail::norm2(face)>1e-30)
            mesh.tris.push_back({a,b,c,static_cast<scan_detail::Index>(i/9)});
    }
    if(mesh.tris.empty()) { mesh={}; return false; }
    mesh.nodes.reserve(mesh.tris.size()/2+1);
    mesh.build(0,static_cast<scan_detail::Index>(mesh.tris.size()));
    return true;
}

inline Contact scanHit(const Vec3& pos,double radius) {
    const auto& mesh=scan_detail::world;
    if(mesh.nodes.empty() || !(radius>0) || !std::isfinite(radius)) return {};
    for(double p:pos) if(!std::isfinite(p)) return {};
    constexpr scan_detail::Index none=0xffffffffU;
    scan_detail::Nearest best{radius*radius,none};
    if(mesh.lowerBound(0,pos)>best.distance2+1e-14) return {};
    mesh.visit(0,pos,best);
    if(best.source==none) return {};
    const double distance=std::sqrt(best.distance2);
    Vec3 n;
    if(distance>1e-12) n=scan_detail::mul(best.offset,1/distance);
    else {
        // Exactly on the triangle plane, the approached side is ambiguous.
        n=scan_detail::mul(best.face,1/std::sqrt(scan_detail::norm2(best.face)));
        if(n[1]<-.95) n=scan_detail::mul(n,-1);
    }
    const double depth=detail::higher(0,radius-distance);
    // Smooth near-horizontal landings over floor-scan noise. Compensate the
    // vertical displacement to separate fully from the original triangle.
    if(n[1]>=.95 && pos[1]-radius<=.95) return {1,{0,1,0},depth/n[1]};
    return {1,n,depth};
}
