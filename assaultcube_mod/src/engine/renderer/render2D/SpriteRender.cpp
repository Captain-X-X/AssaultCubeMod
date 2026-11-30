#include "Renderer2D.h"
#include "SpriteRender.h"

SpriteRenderer::SpriteRenderer()
    : m_state(RenderState::SHUTDOWN), m_pRenderer(nullptr), m_pShader(nullptr)
{

}

SpriteRenderer::~SpriteRenderer()
{
    shutdown();
}

// if pSpriteRShader is nullptr, it will load its own shader.
void SpriteRenderer::initilize(Renderer2D* pRenderer2D, Shader* pSpriteRShader)
{
    if (m_state != RenderState::SHUTDOWN) {
        return;
    }
    m_pRenderer = pRenderer2D;
    m_pShader = pSpriteRShader;

    // these defaults are just for testing!!!!!! remove later
    m_renderTransforms = Transform();
    m_renderTransforms.origin.x = 90.0f;
    m_renderTransforms.origin.y = 90.0f;
    m_renderTransforms.origin.z = 90.0f;

    m_renderTransforms.rotation.x = -90.0f;
    m_renderTransforms.rotation.y = -90.0f;
    m_renderTransforms.rotation.z = -90.0f;

    m_defaultMaterial = g_MaterialMgr.getMaterial("white");
}

void SpriteRenderer::shutdown()
{
    if (m_state == RenderState::SHUTDOWN) {
        return;
    }

    m_pRenderer = nullptr;
    m_pShader = nullptr;
    m_pShader = nullptr;
    
    std::vector<Sprite> emptySpriteVector;
    m_sprites.swap(emptySpriteVector);
}

/*
* ==========
* submit the sprite to m_drawData2D 
* ==========
*/
void SpriteRenderer::submitSprite(const Sprite& sprite)
{
    if (!sprite.isCreated()) {
        return;
    }
    m_sprites.push_back(sprite);
}

// getters
std::vector<Sprite>& SpriteRenderer::getStaticDrawData()
{
    return m_sprites;
}

std::vector<RenderCommand2D> SpriteRenderer::getDrawData()
{
    

    return m_drawData;
}

//
void SpriteRenderer::buildDrawData()
{
    // RenderCommand2D r2d;
    // r2d.type = RenderCommand2DTypes_t::DRAW_INDEXED;
    // r2d.bUseMaterialColour = false;

    // for (size_t i = 0; i < m_sprites.size(); i++) {
    //     r2d.pMesh = &m_sprites[i].getMesh();
    //     r2d.pMaterial = m_sprites[i].getMaterial();
    //     m_drawData.push_back(r2d);
    // }

    // std::sort(m_drawData.begin(), m_drawData.end(), [](const RenderCommand2D& a, const RenderCommand2D& b) {
    //     const Material* matA = a.pMaterial;
    //     const Material* matB = b.pMaterial;

    //     // let the renderer handle nullptr materials
    //     if (matA == nullptr) return false;
    //     if (matB == nullptr) return true;
    //     return matA->getName() < matB->getName();
    // });
}

void SpriteRenderer::submitToRenderer(Renderer2D* pRenderer2D)
{
    Renderer2D* pRender = m_pRenderer;
    if (m_pRenderer == nullptr) {
        if (pRenderer2D == nullptr) {
            return;
        }
        pRender = pRenderer2D;
    }

    pRender->begin();
    pRender->submitCommandList(m_drawData);
    pRender->end();
    pRender->flush();
    m_drawData.clear();
    m_sprites.clear();
}