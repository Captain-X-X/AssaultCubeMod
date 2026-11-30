/*
* ==========
* BROKEN DONT USE UNTILL FIXED WHEN RENDERER IS UPDATED!!!!!!!!!!!!
* ==========
*/
#ifndef SPRITEBATCHRENDERER_H
#define SPRITEBATCHRENDERER_H

#include "Renderer2D.h"

/*
* ==========
* sprite batch renderer
* ==========
*/
class SpriteRenderer
{
private:
    enum RenderState : char {
        SHUTDOWN,
        INIT,
        SUBMIT,
        RENDER
    };
    RenderState                     m_state;
    Renderer2D*                     m_pRenderer;
    Shader*                         m_pShader;
    std::vector<Sprite>             m_sprites;
    std::vector<RenderCommand2D>    m_drawData;
    Transform                       m_renderTransforms; // hud render offset (sprite.pos/rot + m_renderTransforms.pos/rot)
    Material*                       m_defaultMaterial; // this is gotten from matMgr
public:
    SpriteRenderer();
    ~SpriteRenderer();

    // if pSpriteRShader is nullptr, it will load its own shader.
    void initilize(Renderer2D* pRenderer2D, Shader* pSpriteRShader = nullptr);
    void shutdown();

    // submit the sprite 
    void submitSprite(const Sprite& sprite);
    
    // getters
    std::vector<Sprite>& getStaticDrawData();

    // build and clear then return data 
    std::vector<RenderCommand2D> getDrawData();
    
    //
    void buildDrawData(); // call before submitting OR getting draw data
    void submitToRenderer(Renderer2D* pRenderer2D = nullptr);
};

#endif