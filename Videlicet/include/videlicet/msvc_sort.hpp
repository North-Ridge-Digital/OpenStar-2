#pragma once
#include <cstddef>
#include <utility>
#include <vector>

// MSVC 9.0 (VS2008) std::sort, used by the original plugins (I2RoadLabelManager
// sub_10002500 and I2RoadLabelDesign sub_10002B20 both inline this introsort).
// std::sort is unstable, so the order of elements the predicate ranks equal is
// defined by this exact algorithm; libstdc++'s differs. Predicate: less(a,b).
namespace videlicet::msvc {
namespace detail {
constexpr std::ptrdiff_t isort_max=32;

template<class It,class Less> void median3(It first,It mid,It last,Less& less) {
    if(less(*mid,*first)) std::iter_swap(mid,first);
    if(less(*last,*mid)) {
        std::iter_swap(last,mid);
        if(less(*mid,*first)) std::iter_swap(mid,first);
    }
}
template<class It,class Less> void median_of(It first,It mid,It last,Less& less) {
    if(40<last-first) {
        const std::ptrdiff_t step=(last-first+1)/8;
        median3(first,first+step,first+2*step,less);
        median3(mid-step,mid,mid+step,less);
        median3(last-2*step,last-step,last,less);
        median3(first+step,mid,last-step,less);
    } else median3(first,mid,last,less);
}
template<class It,class Less> std::pair<It,It> partition_around(It first,It last,Less& less) {
    It mid=first+(last-first)/2;
    median_of(first,mid,last-1,less);
    It pfirst=mid,plast=pfirst+1;
    while(first<pfirst && !less(*(pfirst-1),*pfirst) && !less(*pfirst,*(pfirst-1))) --pfirst;
    while(plast<last && !less(*plast,*pfirst) && !less(*pfirst,*plast)) ++plast;
    It gfirst=plast,glast=pfirst;
    for(;;) {
        for(;gfirst<last;++gfirst) {
            if(less(*pfirst,*gfirst)) continue;
            if(less(*gfirst,*pfirst)) break;
            std::iter_swap(plast++,gfirst);
        }
        for(;first<glast;--glast) {
            if(less(*(glast-1),*pfirst)) continue;
            if(less(*pfirst,*(glast-1))) break;
            std::iter_swap(--pfirst,glast-1);
        }
        if(glast==first && gfirst==last) return {pfirst,plast};
        if(glast==first) {
            if(plast!=gfirst) std::iter_swap(pfirst,plast);
            ++plast;
            std::iter_swap(pfirst++,gfirst++);
        } else if(gfirst==last) {
            if(--glast!=--pfirst) std::iter_swap(glast,pfirst);
            std::iter_swap(pfirst,--plast);
        } else std::iter_swap(gfirst++,--glast);
    }
}
template<class It,class Less> void insertion_pass(It first,It last,Less& less) {
    if(first==last) return;
    for(It next=first;++next!=last;) {
        It next1=next;
        auto value=*next;
        if(less(value,*first)) {
            // copy_backward(first,next,++next1): every element of [first,next) moves up one place.
            for(It back=next;back!=first;--back) *back=*(back-1);
            *first=value;
        } else {
            for(It first1=next1;less(value,*--first1);next1=first1) *next1=*first1;
            *next1=value;
        }
    }
}
template<class It,class Value,class Less> void heap_push(It first,std::ptrdiff_t hole,std::ptrdiff_t top,Value value,Less& less) {
    for(std::ptrdiff_t index=(hole-1)/2;top<hole && less(*(first+index),value);index=(hole-1)/2) {
        *(first+hole)=*(first+index);
        hole=index;
    }
    *(first+hole)=value;
}
template<class It,class Value,class Less> void heap_adjust(It first,std::ptrdiff_t hole,std::ptrdiff_t bottom,Value value,Less& less) {
    const std::ptrdiff_t top=hole;
    std::ptrdiff_t index=2*hole+2;
    for(;index<bottom;index=2*index+2) {
        if(less(*(first+index),*(first+(index-1)))) --index;
        *(first+hole)=*(first+index);
        hole=index;
    }
    if(index==bottom) {
        *(first+hole)=*(first+(bottom-1));
        hole=bottom-1;
    }
    heap_push(first,hole,top,value,less);
}
template<class It,class Less> void heap_make(It first,It last,Less& less) {
    if(2<=last-first) {
        const std::ptrdiff_t bottom=last-first;
        for(std::ptrdiff_t hole=bottom/2;0<hole;) {
            --hole;
            auto value=*(first+hole);
            heap_adjust(first,hole,bottom,value,less);
        }
    }
}
template<class It,class Less> void heap_sort(It first,It last,Less& less) {
    for(;1<last-first;--last) {
        auto value=*(last-1);
        *(last-1)=*first;
        heap_adjust(first,std::ptrdiff_t(0),std::ptrdiff_t(last-1-first),value,less);
    }
}
template<class It,class Less> void sort(It first,It last,std::ptrdiff_t ideal,Less& less) {
    std::ptrdiff_t count=0;
    for(;isort_max<(count=last-first) && 0<ideal;) {
        const auto mid=partition_around(first,last,less);
        ideal/=2;ideal+=ideal/2;
        if(mid.first-first<last-mid.second) {sort(first,mid.first,ideal,less);first=mid.second;}
        else {sort(mid.second,last,ideal,less);last=mid.first;}
    }
    if(isort_max<count) {heap_make(first,last,less);heap_sort(first,last,less);}
    else if(1<count) insertion_pass(first,last,less);
}
}
template<class It,class Less> void sort(It first,It last,Less less) {
    detail::sort(first,last,last-first,less);
}
}
