#include <raylib.h>
#include <vector>
#include <algorithm>
#include <raymath.h>

const int WIDTH = 800;
const int HEIGHT = 800;

float EPS = std::numeric_limits<float>::epsilon(); // Used to check for points that are nearly collinear

// storing the indices of each plotted point that form a triangle. Since a triangle mesh may use the same vertex point more than once,
// we only store the indices of where the points are stored in a points vector-array
struct Triangle
{
    int a;
    int b;
    int c;
};

// Edge between two vertices of a triangle. Undirected
struct Edge
{
    int a;
    int b;
};

// To compare edges for boundary check and treat them as undirected
bool operator==(const Edge &e1, const Edge &e2)
{
    return (e1.a == e2.a && e1.b == e2.b) || (e1.a == e2.b && e1.b == e2.a);
}

// Used to find orientation of triangle rendering
float crossProduct(Vector2 a, Vector2 b, Vector2 c)
{
    return (b.x - a.x) * (c.y - a.y) - (b.y - a.y) * (c.x - a.x);
}

bool inCircumcircle(const Vector2 &point, const Vector2 &a, const Vector2 &b, const Vector2 &c)
{
    // triangle orientation and crossproduct value: CCW = positive, CW = negative, collinear = near-zero (flat triangle)
    float orientation = crossProduct(a, b, c);
    if (std::fabs(orientation) < EPS) // don't consider collinear points as being inside the circumcircle
    {
        return false;
    }

    // Create 3x3 matrix and find determinant
    float m_a = a.x - point.x;
    float m_b = a.y - point.y;
    float m_c = Vector2LengthSqr(a) - Vector2LengthSqr(point);
    float m_d = b.x - point.x;
    float m_e = b.y - point.y;
    float m_f = Vector2LengthSqr(b) - Vector2LengthSqr(point);
    float m_g = c.x - point.x;
    float m_h = c.y - point.y;
    float m_i = Vector2LengthSqr(c) - Vector2LengthSqr(point);

    // determinant(M) = a(ei - fh) - b(di - fg) + c(dh - eg)
    float determinant = m_a * (m_e * m_i - m_f * m_h) - m_b * (m_d * m_i - m_f * m_g) + m_c * (m_d * m_h - m_e * m_g);

    // CCW Orientation: positive determinant means point is in circumcircle
    // CW Orientation: negative determinant means point is in circumcircle
    if (orientation > 0.0f)
    {
        return determinant > EPS;
    }
    else
    {
        return determinant < -EPS;
    }
}

// Removing bad edges that are shared by two adjacent triangles. If the edge doesn't exist yet that means we can add it to the new boundary
void addOrRemoveEdge(std::vector<Edge> &boundary, Edge e)
{
    auto it = std::find(boundary.begin(), boundary.end(), e);
    if (it == boundary.end()) // edge non-existant in boundary. Add it to boundary
    {
        boundary.push_back(e);
    }
    else // interior edge of a bad triangle. Needs to be removed
    {
        *it = boundary.back();
        boundary.pop_back();
    }
}

std::vector<Triangle> delaunay(const std::vector<Vector2> &pts)
{
    // points stores vertex coordinates, triangles stores the indices of these points in the 'points' array-vector

    std::vector<Triangle> triangles;
    if ((int)pts.size() < 3)
    {
        return triangles;
    }

    // local copy of pts to modify and add 'super' triangle
    std::vector<Vector2> points = pts;

    // Setting the size of the super triangle to be arbitrarily very large, to ensure it contains all plotted points, and scaling it by some value
    float s = 2.0f * (float)fmax(HEIGHT, WIDTH);
    // calculate middle of window to "center" the super triangle on the screen
    Vector2 mid = {WIDTH / 2.0f, HEIGHT / 2.0f};

    // all three indices of the super triangle that contains all plotted points
    Vector2 superTriangleA = {mid.x - 2.0f * s, mid.y - 1.0f * s};
    Vector2 superTriangleB = {mid.x + 0.0f * s, mid.y + 2.0f * s};
    Vector2 superTriangleC = {mid.x + 2.0f * s, mid.y - 1.0f * s};

    int indexA = (int)points.size();
    points.push_back(superTriangleA);

    int indexB = (int)points.size();
    points.push_back(superTriangleB);

    int indexC = (int)points.size();
    points.push_back(superTriangleC);

    // store indices of where each vertex of the super triangle is located in the points array-vector
    triangles.push_back({indexA, indexB, indexC});

    for (int pointi = 0; pointi < (int)pts.size(); pointi++)
    {
        Vector2 p = points[pointi];

        std::vector<int> badTrianglesIndex;
        for (int t = 0; t < (int)triangles.size(); t++)
        {
            const Triangle &triangle = triangles[t];

            if (inCircumcircle(p, points[triangle.a], points[triangle.b], points[triangle.c]))
            {
                badTrianglesIndex.push_back(t); // triangles[t] contains a point in its circumcircle, therefore it is a bad triangle and won't be drawn
            }
        }

        // "cavities" (holes) are created whenever a point is found inside a circumcircle. Edges need to be fixed to account for the point
        std::vector<Edge> boundary;
        for (int index : badTrianglesIndex)
        {
            Triangle triangle = triangles[index];
            addOrRemoveEdge(boundary, {triangle.a, triangle.b});
            addOrRemoveEdge(boundary, {triangle.b, triangle.c});
            addOrRemoveEdge(boundary, {triangle.c, triangle.a});
        }

        // vector-array of size triangles. Avoids having to remove bad triangles in place
        std::vector<bool> flagBadTriangles(triangles.size(), false);
        for (int i : badTrianglesIndex)
        {
            flagBadTriangles[i] = true; // mark index as bad triangle index
        }

        std::vector<Triangle> kept; // new triangle list to replace current triangles list
        for (int t = 0; t < (int)triangles.size(); ++t)
        {
            if (flagBadTriangles[t] == false)
            {
                kept.push_back(triangles[t]); // bad t
            }
        }
        triangles = kept; // swap old list of triangles with new list of triangles
        for (auto e : boundary)
        {
            triangles.push_back({e.a, e.b, pointi});
        }
    }

    // remove any triangle that uses a vertex belonging to the super triangle
    std::vector<Triangle> finalTrianglesList;
    for (Triangle &t : triangles)
    {
        if (t.a < (int)pts.size() && t.b < (int)pts.size() && t.c < (int)pts.size())
        {
            finalTrianglesList.push_back(t);
        }
    }

    return finalTrianglesList;
}

int main()
{

    InitWindow(WIDTH, HEIGHT, "Delaunay Triangulation");

    std::vector<Vector2> points;
    std::vector<Triangle> mesh;

    // main 'game' loop
    while (!WindowShouldClose())
    {
        if (IsMouseButtonPressed(MOUSE_LEFT_BUTTON))
        {
            points.push_back(GetMousePosition()); // add point using left mouse click
            mesh = delaunay(points);              // re-calculate mesh with new added point
        }

        BeginDrawing();
        ClearBackground(WHITE);

        DrawText("Left click to add points", 16, 12, 18, BLUE);

        for (const Triangle &t : mesh)
        {
            DrawTriangleLines(points[t.a], points[t.b], points[t.c], BLACK);
        }

        // draw dot over each plotted vertex point
        for (int i = 0; i < (int)points.size(); i++)
        {
            DrawCircleV(points[i], 3.0f, RED);
        }
        EndDrawing();
    }

    CloseWindow();
    return 0;
}