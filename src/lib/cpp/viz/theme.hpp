#pragma once

#include "raylib.h"

namespace gv {

constexpr float kNodeRadius = 20.0f;
constexpr float kEdgeHitTolerance = 6.0f;

struct Theme {
    // Cores de nos por papel
    static constexpr Color kNodeUnvisited = {154, 160, 166, 255}; // #9AA0A6
    static constexpr Color kNodeFrontier  = {242, 193, 78, 255};  // #F2C14E
    static constexpr Color kNodeCurrent   = {242, 107, 56, 255};  // #F26B38
    static constexpr Color kNodeFinished  = {59, 130, 196, 255};  // #3B82C4
    static constexpr Color kNodeResult    = {47, 166, 106, 255};  // #2FA66A
    static constexpr Color kNodeBorder    = {38, 42, 48, 255};
    static constexpr Color kNodeText      = {255, 255, 255, 255};

    // Cores de arestas por papel
    static constexpr Color kEdgeNormal    = {136, 136, 136, 255}; // #888888
    static constexpr Color kEdgeExamined  = {242, 193, 78, 255};
    static constexpr Color kEdgeCandidate = {242, 193, 78, 255};
    static constexpr Color kEdgeTree      = {47, 166, 106, 255};
    static constexpr Color kEdgeRejected  = {196, 199, 204, 255};
    static constexpr Color kEdgeBack      = {217, 72, 72, 255};
    static constexpr Color kEdgeForward   = {142, 84, 233, 255};
    static constexpr Color kEdgeCross     = {28, 168, 158, 255};
    static constexpr Color kEdgeResult    = {27, 122, 75, 255};

    static constexpr Color kCanvasBg      = {248, 249, 251, 255};
    static constexpr Color kWeightText    = {45, 52, 60, 255};
    static constexpr Color kWeightBg      = {248, 249, 251, 220};
};

} // namespace gv
