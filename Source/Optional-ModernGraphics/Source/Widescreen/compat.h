#pragma once
#include <algorithm>
#include <type_traits>
template<class T,class U> constexpr typename std::common_type<T,U>::type WinMin(T a,U b){return a<b?a:b;}
template<class T,class U> constexpr typename std::common_type<T,U>::type WinMax(T a,U b){return a>b?a:b;}
