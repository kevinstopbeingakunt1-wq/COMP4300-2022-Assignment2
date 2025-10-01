#include "Game.h"

#include <iostream>
#include <fstream>

Game::Game(const std::string& config)
{
	init(config);
}

void Game::init(const std::string& path)
{
	// TODO: read in config file here
	//		 use the premade PlayerConfig, EnemyConfig, BulletConfig variables
	
	std::ifstream fin(path);
	std::string word;

	fin >> word;

	if (word == "Window")
	{
		unsigned int wWidth, wHeight, FL;
		bool FS;

		fin >> wWidth >> wHeight >> FL >> FS;

		// set up default window parameters
		if (FS == 0)
		{
			m_window.create(sf::VideoMode({ wWidth, wHeight }), "Assignment 2", sf::Style::Default, sf::State::Windowed);
		}
		else
			m_window.create(sf::VideoMode({ wWidth, wHeight }), "Assignment 2", sf::Style::Default, sf::State::Fullscreen);
		
		m_window.setFramerateLimit(FL);
	}

	fin >> word;


	if (word == "Font")
	{
		std::string fileDir;
		int fontS, fontR, fontG, fontB;
		fin >> fileDir >> fontS >> fontR >> fontG >> fontB;
		if (!m_font.openFromFile(fileDir))
		{
			std::cerr << "Error loading font.\n";
		}
	}

	fin >> word;

	if (word == "Player")
	{
		fin >> m_playerConfig.SR >> m_playerConfig.CR >> m_playerConfig.S >> m_playerConfig.FR >> m_playerConfig.FG >> m_playerConfig.FB
			>> m_playerConfig.OR >> m_playerConfig.OG >> m_playerConfig.OB >> m_playerConfig.OT >> m_playerConfig.V;
	}

	fin >> word;

	if (word == "Enemy")
	{
		fin >> m_enemyConfig.SR >> m_enemyConfig.CR >> m_enemyConfig.SMIN >> m_enemyConfig.SMAX >> m_enemyConfig.OR >> m_enemyConfig.OG
			>> m_enemyConfig.OB >> m_enemyConfig.OT >> m_enemyConfig.VMIN >> m_enemyConfig.VMAX >> m_enemyConfig.L >> m_enemyConfig.SI;
	}

	fin >> word;

	if (word == "Bullet")
	{
		fin >> m_bulletConfig.SR >> m_bulletConfig.CR >> m_bulletConfig.S >> m_bulletConfig.FR >> m_bulletConfig.FG >> m_bulletConfig.FB
			>> m_bulletConfig.OR >> m_bulletConfig.OG >> m_bulletConfig.OB >> m_bulletConfig.OT >> m_bulletConfig.V >> m_bulletConfig.L;
	}

	spawnPlayer();
}

void Game::run()
{
	// TODO: add pause functionality in here
	//		 some systems should function while paused (rendering)
	//		 some systems shouldn't (movement, userinput)
	while (m_running)
	{
		m_entities.update();

		if (!m_paused)
		{
			sEnemySpawner();
			sMovement();
			sCollision();
			sLifespan();
			m_currentFrame++;
		}
		sUserInput();
		sRender();

		// increment current frame
		// may need to be moved when pause implemented
		
	}
}

void Game::setPaused(bool paused)
{
	// TODO
	m_paused = paused;

}

 // respawn player in the middle of the screen
void Game::spawnPlayer()
{
	// TODO: finish adding all properties of the player with the correct values from config

	// we create every entity by calling EntityManager.addEntity(tag)
	// This returns a std::shared_ptr<Entity>, so we use 'auto' to save typing
	auto entity = m_entities.addEntity("player");

	// give this entity a Transform so it spawns at center with velocity (1,1) and angle 0
	float centreX = m_window.getSize().x / 2.0f;
	float centreY = m_window.getSize().y / 2.0f;

	entity->cTransform = std::make_shared<CTransform>(Vec2(centreX, centreY), Vec2(1.0f, 1.0f), 0.0f);

	// the entity's shape will have radius SR, V sides, fill color FRGB, outline of color ORGB and thickness OT
	entity->cShape = std::make_shared<CShape>(m_playerConfig.SR, 
											  m_playerConfig.V, 
											  sf::Color(m_playerConfig.FR, m_playerConfig.FG, m_playerConfig.FB),
											  sf::Color(m_playerConfig.OR, m_playerConfig.OG, m_playerConfig.OB),
											  m_playerConfig.OT);

	// entity should have collision
	entity->cCollision = std::make_shared<CCollision>(m_playerConfig.CR);

	// add input component so we can use inputs
	entity->cInput = std::make_shared<CInput>();

	// since we want this entity to be our player, set our Game's player variable to be this entity
	// this goes slightly against the EntityManager paradigm, but we use the player so much it's worth it
	m_player = entity;
}

 // spawn enemy at random position
void Game::spawnEnemy()
{
	// TODO: make sure enemy is spawned properly with m_enemyConfig variables
	//		 the enemy must be spawned completely within the bounds of the window

	// create entity with entitymanager
	auto enemy = m_entities.addEntity("enemy");

	// generate random position
	float ex = rand() % m_window.getSize().x;
	float ey = rand() % m_window.getSize().y;

	// generate random direction
	float ea = rand() % 360;

	// generate random velocity
	float S = (rand() % (int) m_enemyConfig.SMAX) + m_enemyConfig.SMIN;
	Vec2 eVel(S * cos(ea), S * sin(ea));

	// assign position, velocity, angle
	enemy->cTransform = std::make_shared<CTransform>(Vec2(ex, ey), eVel, ea);

	// give shape
	int ev = (rand() % m_enemyConfig.VMAX) + m_enemyConfig.VMIN;

	enemy->cShape = std::make_shared<CShape>(
		m_enemyConfig.SR, 
		ev, 
		sf::Color::Black,
		sf::Color(m_enemyConfig.OR, m_enemyConfig.OG, m_enemyConfig.OB),
		m_enemyConfig.OT);

	// set collision radius
	enemy->cCollision = std::make_shared<CCollision>(m_enemyConfig.CR);

	// record when the most recent enemy was spawned
	m_lastEnemySpawnTime = m_currentFrame;
}

 // spawns the small enemmies when a large one (input entity e) dies
void Game::spawnSmallEnemies(std::shared_ptr<Entity> e)
{
	// TODO: spawn small enemies at the location of the input enemy e

	// when we create the smaller enemy, we have to read the values of the original enemy
	// - spawn a number of small enemies equal to vertices of original
	// - set each small enemy to the same color as original and half the size
	// - small enemies are worth double points of the original enemy

	// get vertices of input enemy e and make that number of smallEnemies 

	if (e->cLifespan)
	{
		return;
	}

	int eVerts = e->cShape->circle.getPointCount();

	for (int i = 0; i < eVerts; i++)
	{
		auto smallEnemy = m_entities.addEntity("enemy");

		// generate direction making sure its sequential
		float seAng = (2 * 3.14159 / eVerts) * i;

		// get speed
		Vec2 seVel(5.0 * cos(seAng), 5.0 * sin(seAng));

		// get position
		Vec2 sePos(e->cTransform->pos.x, e->cTransform->pos.y);

		// get color and outline thickness
		sf::Color seFCol = e->cShape->circle.getFillColor();
		sf::Color seOCol = e->cShape->circle.getOutlineColor();
		int seOT = e->cShape->circle.getOutlineThickness();

		// get radius
		int seSR = e->cShape->circle.getRadius() / 2;
		int seCR = e->cCollision->radius / 2;

		// set lifetime
		smallEnemy->cLifespan = std::make_shared<CLifespan>(m_enemyConfig.L);

		// set cTransform (pos, vel, angle)
		smallEnemy->cTransform = std::make_shared<CTransform>(sePos, seVel, 0);

		// set cShape (SR, vert, fill, outline, thickness)
		smallEnemy->cShape = std::make_shared<CShape>(seSR, eVerts, seFCol, seOCol, seOT);

		// set collision radius
		smallEnemy->cCollision = std::make_shared<CCollision>(seCR);

	}

}

void Game::spawnBullet(std::shared_ptr<Entity> entity, const Vec2& target)
{
	// TODO: implement spawning a bullet that moves toward target
	//		 - bullet speed is given as scalar
	//		 - you must set velocity by using formula in notes

	if (m_paused)
	{
		return;
	}

	// create entity
	auto bullet = m_entities.addEntity("bullet");

	// set position to player's position
	bullet->cTransform = std::make_shared<CTransform>(Vec2(m_player->cTransform->pos.x, m_player->cTransform->pos.y), Vec2(0,0), 0.0f);

	// give shape
	bullet->cShape = std::make_shared<CShape>(
		m_bulletConfig.SR, 
		m_bulletConfig.V, 
		sf::Color(m_bulletConfig.FR, m_bulletConfig.FG, m_bulletConfig.FB),
		sf::Color(m_bulletConfig.OR, m_bulletConfig.OG, m_bulletConfig.OB),
		m_bulletConfig.OT);

	// set collision radius
	bullet->cCollision = std::make_shared<CCollision>(m_bulletConfig.CR);

	// create velocity vector
	float bspeed = m_bulletConfig.S;
	Vec2 bdiff = bullet->cTransform->pos.operator -(target);
	bdiff.operator *=(-1.0f);
	float length = bullet->cTransform->pos.dist(target);
	bullet->cTransform->velocity = Vec2(bspeed * bdiff.x / length, bspeed * bdiff.y / length);

	// set lifetime
	bullet->cLifespan = std::make_shared<CLifespan>(m_bulletConfig.L);
}

void Game::spawnSpecialWeapon(std::shared_ptr<Entity> entity)
{
	// TODO: implement your own special weapon
}

void Game::sMovement()
{
	// TODO: implement all entity movement in this function
	//		 you should read m_player->cInput component to determine if the player is moving

	m_player->cTransform->velocity = { 0.0f , 0.0f };

	float pX = m_player->cTransform->pos.x, 
		  pY = m_player->cTransform->pos.y, 
		  pR = m_player->cCollision->radius + m_player->cShape->circle.getOutlineThickness();

	// implement player movement and limit to window
	if (m_player->cInput->up)
	{
		if (pY < pR)
		{
			m_player->cTransform->velocity.y = 0;
		}
		else
			m_player->cTransform->velocity.y = -m_playerConfig.S;
	}
	if (m_player->cInput->left)
	{
		if (pX < pR)
		{
			m_player->cTransform->velocity.x = 0;
		}
		else 
			m_player->cTransform->velocity.x = -m_playerConfig.S;
	}
	if (m_player->cInput->down)
	{
		if (pY > m_window.getSize().y - pR)
		{
			m_player->cTransform->velocity.y = 0;
		}
		else
			m_player->cTransform->velocity.y = m_playerConfig.S;
	}
	if (m_player->cInput->right)
	{
		if (pX > m_window.getSize().x - pR)
		{
			m_player->cTransform->velocity.x = 0;
		}
		else
			m_player->cTransform->velocity.x = m_playerConfig.S;
	}

	// make sure max speed is the one given
	// vector math
	/*

	*/
	
	m_player->cTransform->pos.x += m_player->cTransform->velocity.x;
	m_player->cTransform->pos.y += m_player->cTransform->velocity.y;
	
	// make enemies move
	for (auto& e : m_entities.getEntities("enemy"))
	{
		e->cTransform->pos.x += e->cTransform->velocity.x;
		e->cTransform->pos.y += e->cTransform->velocity.y;
	}

	// make bullet move
	for (auto& b : m_entities.getEntities("bullet"))
	{
		b->cTransform->pos.x += b->cTransform->velocity.x;
		b->cTransform->pos.y += b->cTransform->velocity.y;
	}

	// make enemies bounce off walls
	for (auto& e : m_entities.getEntities("enemy"))
	{
		if (e->cTransform->pos.x > (m_window.getSize().x - e->cCollision->radius) || (e->cTransform->pos.x < e->cCollision->radius))
		{
			e->cTransform->velocity.x *= -1.0f;
		}
		if (e->cTransform->pos.y > (m_window.getSize().y - e->cCollision->radius) || (e->cTransform->pos.y < e->cCollision->radius))
		{
			e->cTransform->velocity.y *= -1.0f;
		}
	}
}

void Game::sLifespan()
{
	// TODO: implement all lifespan functionality
	//
	// for all entities
	//		if entity has no lifespan component, skip
	//		if entity has >0 remaining lifespan, subtract 1
	//		if entity has lifespan and is alive
	//			scale alpha channel
	//		if entity has lifespan and its time is up
	//			destroy entity

	for (auto& e : m_entities.getEntities())
	{
		if (e->cLifespan)
		{
			e->cLifespan->remaining -= 1;
			
			if (e->cLifespan->total && e->isActive())
			{
				sf::Color fColor = e->cShape->circle.getFillColor();
				sf::Color oColor = e->cShape->circle.getOutlineColor();

				int alpha = 255 * e->cLifespan->remaining / e->cLifespan->total;

				e->cShape->circle.setFillColor(sf::Color(fColor.r, fColor.g, fColor.b, alpha));
				e->cShape->circle.setOutlineColor(sf::Color(oColor.r, oColor.g, oColor.b, alpha));
				
			}
			
			if (e->cLifespan->remaining == 0)
			{
				e->destroy();
			}
		}
	}
}

void Game::sCollision()
{
	// TODO: implement all proper collisions between entities
	//		 be sure to use the collision radius not shape radius

	for (auto& b : m_entities.getEntities("bullet"))
	{
		for (auto& e : m_entities.getEntities("enemy"))
		{
			// calculate distance between enemy and bullet
			float distance = b->cTransform->pos.dist(e->cTransform->pos);

			// calculate collision
			if (distance < (b->cCollision->radius + e->cCollision->radius))
			{
				b->destroy();
				spawnSmallEnemies(e);
				if (!e->cLifespan)
				{
					m_score += e->cShape->circle.getPointCount() * 100;
				}
				else
					m_score += e->cShape->circle.getPointCount() * 200;
				e->destroy();
			}
		}
	}

	for (auto& e : m_entities.getEntities("enemy"))
	{
		float distance = e->cTransform->pos.dist(m_player->cTransform->pos);

		if (distance < (e->cCollision->radius + m_player->cCollision->radius))
		{
			spawnSmallEnemies(e);
			e->destroy();
			m_player->destroy();
			spawnPlayer();
		}
	}
}

void Game::sEnemySpawner()
{
	// TODO: code which implements enemy spawning should go here
	//		 use (m_currentFrame - m_lastEnemySpawnTime) to determine how long since last enemy spawned

	if (m_currentFrame > (m_lastEnemySpawnTime + 100) )
	{
		spawnEnemy();
	}

}

void Game::sRender()
{
	// TODO: change the code below to draw ALL entities
	//		 sample drawing of the player entity that we have created
	m_window.clear();
	
	for (auto e : m_entities.getEntities())
	{
		// set the position of the shape based on the entity's transform->pos
		e->cShape->circle.setPosition({ e->cTransform->pos.x, e->cTransform->pos.y });

		// set the rotation of the shape based on the entity's transform->angle
		e->cTransform->angle += 1.0f;
		e->cShape->circle.setRotation( sf::degrees(e->cTransform->angle) );

		// draw the entity's sf::CircleShape
		m_window.draw(e->cShape->circle);
	}

	sf::Text scoreText(m_font);
	std::string scoreString = "SCORE: " + std::to_string(m_score);
	scoreText.setString(scoreString);
	m_window.draw(scoreText);

	m_window.display();
}

void Game::sUserInput()
{
	// TODO: handle user input here
	//		 note that you should only be setting the player's input component variables here
	//		 you should not implement the player's movement logic here
	//		 the movement system will read the variables you set in this function

	while (const std::optional event = m_window.pollEvent())
	{
		if (event->is<sf::Event::Closed>())
		{
			m_window.close();
		}

		if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>())
		{
			switch (keyPressed->scancode)
			{
			case sf::Keyboard::Scancode::Escape:
				m_window.close();
				m_running = false;
				break;
			case sf::Keyboard::Scancode::W:
				m_player->cInput->up = true;
				break;
			case sf::Keyboard::Scancode::A:
				m_player->cInput->left = true;
				break;
			case sf::Keyboard::Scancode::S:
				m_player->cInput->down = true;
				break;
			case sf::Keyboard::Scancode::D:
				m_player->cInput->right = true;
				break;
			default:
				break;
			}
		}

		if (const auto* keyReleased = event->getIf<sf::Event::KeyReleased>())
		{
			switch (keyReleased->scancode)
			{
			case sf::Keyboard::Scancode::W:
				m_player->cInput->up = false;
				break;
			case sf::Keyboard::Scancode::A:
				m_player->cInput->left = false;
				break;
			case sf::Keyboard::Scancode::S:
				m_player->cInput->down = false;
				break;
			case sf::Keyboard::Scancode::D:
				m_player->cInput->right = false;
				break;
			case sf::Keyboard::Scancode::P:
				if (m_paused == true)
				{
					setPaused(false);
				}
				else
					setPaused(true);
			default:
				break;
			}
		}

		if (const auto* mouseButtonPressed = event->getIf<sf::Event::MouseButtonPressed>()) 
		{
			if (mouseButtonPressed->button == sf::Mouse::Button::Left)
			{
				// call spawnbullet here
				spawnBullet(m_player, Vec2(sf::Mouse::getPosition(m_window).x, sf::Mouse::getPosition(m_window).y));
			}

			if (mouseButtonPressed->button == sf::Mouse::Button::Right)
			{
				std::cout << "RMB pressed,\n";
				// call spawnspecialweapon here
			}
		}
	}
}