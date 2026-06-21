#include <graphics.h>
#include <string>
#include <windows.h>
#include <vector>
#include <iostream>
#include <math.h>

//常量
const int WINDOW_WIDTH = 1280;
const int WINDOW_HEIGHT = 720;
bool running = true;
bool is_game_start = false;
const int BUTTON_WIDTH = 192;
const int BUTTON_HEIGHT = 75;


//背景音乐
#pragma comment(lib, "Winmm.lib")

//将加载的图片背景作透明处理
#pragma comment(lib, "MSIMG32.LIB")
inline void putimage_alpha(int x, int y, IMAGE* img)
{
	int w = img->getwidth();
	int h = img->getheight();
	AlphaBlend(GetImageHDC(NULL), x, y, w, h,
		GetImageHDC(img), 0, 0, w, h, { AC_SRC_OVER, 0, 255, AC_SRC_ALPHA });
}
//图集类
class Atlas
{
public:
	Atlas(const wchar_t* path, int num)
	{
		TCHAR path_file[256];
		for (int i = 0; i < num; i++)
		{
			IMAGE* frame = new IMAGE();
			_stprintf_s(path_file, path, i);
			loadimage(frame, path_file);
			frame_list.push_back(frame);
		}
	}

	~Atlas()
	{
		for (int i = 0; i < frame_list.size(); i++)
		{
			delete frame_list[i];
		}
	}
public:
	std::vector<IMAGE*> frame_list;
};

//四个动画
Atlas* Atlas_player_left;
Atlas* Atlas_player_right;
Atlas* Atlas_enemy_left;
Atlas* Atlas_enemy_right;

//动画类
class Animation
{
public:
	Animation(Atlas* Atlas, int interval)
	{
		interval_ms = interval; 
		anim_atlas = Atlas;
	}

	~Animation() = default;
	

	void Play(int x, int y, int delta)//绘制
	{
		timer = timer + delta;
		if (timer > interval_ms)
		{
			current_image_index = (current_image_index + 1) % anim_atlas->frame_list.size();
			timer = 0;
		}
		putimage_alpha(x, y, anim_atlas->frame_list[current_image_index]);
	}

private:
	Atlas* anim_atlas;
	int interval_ms = 0;
	int timer = 0;
	int current_image_index = 0;
	
};

//玩家类
class Player
{
public:
	Player()
	{
		anim_left = new Animation(Atlas_player_left, 45);
		anim_right = new Animation(Atlas_player_right, 45);
		loadimage(&img_shadow, _T("img/shadow_player.png"));
	}
	~Player()
	{
		delete anim_left;
		delete anim_right;
	}

	void ProcessEvent(const ExMessage& msg)
	{
		switch (msg.message)
		{
		case WM_KEYDOWN:
			switch (msg.vkcode)
			{
			case VK_UP:
				is_move_up = true;
				break;
			case VK_DOWN:
				is_move_down = true;
				break;
			case VK_LEFT:
				is_move_left = true;
				break;
			case VK_RIGHT:
				is_move_right = true;
				break;
			}
			break;
		case WM_KEYUP:
			switch (msg.vkcode)
			{
			case VK_UP:		
				is_move_up = false;
				break;
			case VK_DOWN:	
				is_move_down = false;
				break;
			case VK_LEFT:	
				is_move_left = false;
				break;
			case VK_RIGHT:	
				is_move_right = false;
				break;
			}
			break;
		}
	}
	

	void Move()
	{
		int dir_x = is_move_right - is_move_left;
		int dir_y = is_move_down - is_move_up;
		double len_dir = sqrt(dir_x * dir_x + dir_y * dir_y);
		if (len_dir != 0)
		{
			player_pos.x = player_pos.x + int(player_speed * dir_x / len_dir);
			player_pos.y = player_pos.y + int(player_speed * dir_y / len_dir);
		}
		if (player_pos.x < 0) player_pos.x = 0;
		if (player_pos.y < 0) player_pos.y = 0;
		if (player_pos.x > WINDOW_WIDTH - player_width) player_pos.x = WINDOW_WIDTH - player_width;
		if (player_pos.y > WINDOW_HEIGHT - player_height) player_pos.y = WINDOW_HEIGHT - player_height;

	}

	void Draw(const int delta)
	{
		int shadow_pos_x = player_pos.x + (player_width - shadow_width) / 2;
		int shadow_pos_y = player_pos.y + player_height - 8;
		putimage_alpha(shadow_pos_x, shadow_pos_y, &img_shadow);

		int dir = is_move_right - is_move_left;
		if (dir > 0)
			facing_left = false;
		if (dir < 0)
			facing_left = true;

		if (facing_left)
			anim_left->Play(player_pos.x, player_pos.y, delta);
		else
			anim_right->Play(player_pos.x, player_pos.y, delta);
	}
	
	POINT Get_pos() const
	{
		return player_pos;
	}

private:
	POINT player_pos{ 250,250 };
	const int player_speed = 5;
	const int shadow_width = 30;

public:
	const int player_width = 80;
	const int player_height = 80;
	int score = 0;

private:
	IMAGE img_shadow;
	Animation* anim_left;
	Animation* anim_right;
	bool is_move_right = false;
	bool is_move_left = false;
	bool is_move_up = false;
	bool is_move_down = false;
	bool facing_left = false;
};

class Bullet
{
public:
	POINT position = { 0,0 };
public:
	Bullet() = default;
	~Bullet() = default;
	void Draw()
	{
		setlinecolor(BLUE);
		setfillcolor(RED);
		fillcircle(position.x, position.y, radius);
	}
private:
	int radius = 8;
};

void UpdateBullets(std::vector<Bullet>& bullet_list, const Player& player)
{
	const double RADIAL_SPEED = 0.0045;
	const double TANGENT_SPEED = 0.0055;
	double angle = 2 * 3.1415 / bullet_list.size();
	const POINT player_pos = player.Get_pos();

	double radius = 100 + 25 * sin(GetTickCount() * TANGENT_SPEED);
	for (int i = 0; i < bullet_list.size(); i++)
	{
		bullet_list[i].position.x = player_pos.x + player.player_width / 2 + int(radius * cos(angle * i + GetTickCount() * RADIAL_SPEED));
		bullet_list[i].position.y = player_pos.y + player.player_height / 2 + int(radius * sin(angle * i + GetTickCount() * RADIAL_SPEED));
	}
}

class Enemy
{
public:
	Enemy()
	{
		anim_left = new Animation(Atlas_enemy_left, 45);
		anim_right = new Animation(Atlas_enemy_right, 45);
		loadimage(&img_shadow, _T("img/shadow_image.png"));

		SpawnEdge Edge = SpawnEdge(rand() % 4);
		switch (Edge)
		{
		case SpawnEdge::Up:
			enemy_pos.y = -enemy_height;
			enemy_pos.x = rand() % WINDOW_WIDTH;
			break;
		case SpawnEdge::Down:
			enemy_pos.y = WINDOW_HEIGHT;
			enemy_pos.x = rand() % WINDOW_WIDTH;
			break;
		case SpawnEdge::Left:
			enemy_pos.x = -enemy_width;
			enemy_pos.y = rand() % WINDOW_HEIGHT;
			break;
		case SpawnEdge::Right:
			enemy_pos.x = WINDOW_WIDTH;
			enemy_pos.y = rand() % WINDOW_HEIGHT;
			break;
		}
	}

	~Enemy()
	{
		delete anim_left;
		delete anim_right;
	}

	void Move(const Player& player)
	{
		const POINT& player_pos = player.Get_pos();
		int dir_x = player_pos.x - enemy_pos.x;

		if (dir_x > 0) facing_left = false;
		else facing_left = true;

		int dir_y = player_pos.y - enemy_pos.y;
		double len_dir = sqrt(dir_x * dir_x + dir_y * dir_y);
		if (len_dir != 0)
		{
			enemy_pos.x = enemy_pos.x + int(enemy_speed * dir_x / len_dir);
			enemy_pos.y = enemy_pos.y + int(enemy_speed * dir_y / len_dir);
		}
	}

	void Draw(Player& player, const int delta)
	{
		int shadow_pos_x = enemy_pos.x + (enemy_width - shadow_width) / 2;
		int shadow_pos_y = enemy_pos.y + enemy_height - 8;
		putimage_alpha(shadow_pos_x, shadow_pos_y, &img_shadow);

		if (facing_left)
			anim_left->Play(enemy_pos.x, enemy_pos.y, delta);
		else
			anim_right->Play(enemy_pos.x, enemy_pos.y, delta);
	}

	bool CheckBulletCollision(const Bullet& bullet)
	{
		bool is_overlap_x = bullet.position.x >= enemy_pos.x && bullet.position.x <= enemy_pos.x + enemy_width;
		bool is_overlap_y = bullet.position.y >= enemy_pos.y && bullet.position.y <= enemy_pos.y + enemy_height;
		return is_overlap_x && is_overlap_y;
	}

	bool CheckPlayerCollision(const Player& player)
	{
		POINT center_point = {enemy_pos.x + enemy_width / 2, enemy_pos.y + enemy_height / 2 };
		const POINT player_pos = player.Get_pos();
		bool is_overlap_x = center_point.x >= player_pos.x && center_point.x <= player_pos.x + enemy_width;
		bool is_overlap_y = center_point.y >= player_pos.y && center_point.y <= player_pos.y + enemy_height;
		return is_overlap_x && is_overlap_y;
	}

	void Hurt()
	{
		alive = false;
	}

	bool CheckAlive()
	{
		return alive;
	}

private:
	enum class SpawnEdge
	{
		Up,
		Down,
		Left,
		Right
	};

	const int enemy_width = 80;
	const int enemy_height = 80;
	const int shadow_width = 48;
	int enemy_speed = 2;
	POINT enemy_pos{ 250, 250 };
	Animation* anim_left;
	Animation* anim_right;
	IMAGE img_shadow;
	bool facing_left;
	bool alive = true;

};

void TryGenerateEnemy(std::vector<Enemy*>& enemy_list)
{
	const int INTERVAL = 100;
	static int counter = 0;
	if ((counter++) % INTERVAL == 0)
	{
		enemy_list.push_back(new Enemy());
	}
}

void DeleteEnemy(std::vector<Enemy*>& enemy_list)
{
	for (size_t i = 0; i < enemy_list.size(); i++)
	{
		bool alive = enemy_list[i]->CheckAlive();
		Enemy* enemy = enemy_list[i];
		if (alive == false)
		{
			std::swap(enemy_list[i], enemy_list.back());
			enemy_list.pop_back();
			delete enemy;
		}
	}
}

void DrawPlayerScore(int score)
{
	static TCHAR text[64];
	_stprintf_s(text, _T("玩家当前得分：%d"), score);
	setbkmode(TRANSPARENT);
	settextcolor(RGB(255, 85, 185));
	outtextxy(10, 10, text);
}


class Button
{
public:
	Button(RECT rect, const wchar_t* path_img_idle, const wchar_t* path_img_hovered, const wchar_t* path_img_push)
	{
		region = rect;
		loadimage(&img_idle, path_img_idle);
		loadimage(&img_hovered, path_img_hovered);
		loadimage(&img_push, path_img_push);
	}

	~Button() = default;
	
	void ProcessEvent(const ExMessage& msg)//按钮在鼠标不同状态下的对应状态
	{
		switch (msg.message)
		{
		case WM_MOUSEMOVE:
			if (status == Status::Idle && CheckCursorHit(msg.x, msg.y))
				status = Status::Hovered;
			else if (status == Status::Hovered && !CheckCursorHit(msg.x, msg.y))
				status = Status::Idle;
			break;
		case WM_LBUTTONDOWN:
			if (CheckCursorHit(msg.x, msg.y))
				status = Status::Push;
			break;
		case WM_LBUTTONUP:
			if (status == Status::Push)
				OnClick();
			break;
		default:
			break;
			
		}
	}

	void Draw()
	{
		switch (status)
		{
		case Status::Idle:
			putimage(region.left, region.top, &img_idle);
			break;
		case Status::Hovered:
			putimage(region.left, region.top, &img_hovered);
			break;
		case Status::Push:
			putimage(region.left, region.top, &img_push);
			break;
		}
	}

protected:
	virtual void OnClick() = 0;

private:
	enum class Status
	{
		Idle,
		Hovered,
		Push
	};

private:
	bool CheckCursorHit(int x, int y)
	{
		return x >= region.left && x <= region.right && y >= region.top && y <= region.bottom;
	}

private:
	RECT region;//位置
	IMAGE img_idle;//空闲
	IMAGE img_hovered;//悬停
	IMAGE img_push;//按下
	Status status = Status::Idle;
};

class StartGameButton : public Button
{
public:
	StartGameButton(RECT rect, const wchar_t* path_img_idle, const wchar_t* path_img_hovered, const wchar_t* path_img_push)
		:Button(rect, path_img_idle, path_img_hovered, path_img_push)
	{

	}
	~StartGameButton() = default;

protected:
	void OnClick()
	{
		is_game_start = true;
		mciSendString(_T("play bgm repeat from 0"), NULL, 0, NULL);
	}
};

class QuitGameButton : public Button
{
public:
	QuitGameButton(RECT rect, const wchar_t* path_img_idle, const wchar_t* path_img_hovered, const wchar_t* path_img_push)
		:Button(rect, path_img_idle, path_img_hovered, path_img_push)
	{

	}
	~QuitGameButton() = default;

protected:
	void OnClick()
	{
		running = false;
	}
};

int main()
{
	//加载主界面按钮
	RECT region_btn_start_game, region_btn_quit_game;
	//加载四个动画
	Atlas_player_left = new Atlas(_T("img/player_left_%d.png"), 6);
	Atlas_player_right = new Atlas(_T("img/player_right_%d.png"), 6);
	Atlas_enemy_left = new Atlas(_T("img/enemy_left_%d.png"), 6);
	Atlas_enemy_right = new Atlas(_T("img/enemy_right_%d.png"), 6);
	//背景图片
	initgraph(WINDOW_WIDTH, WINDOW_HEIGHT);
	//加载音频
	mciSendString(_T("open mus/bgm.mp3 alias bgm"), NULL, 0, NULL);
	mciSendString(_T("open mus/hit.wav alias hit"), NULL, 0, NULL);
	//mciSendString(_T("play bgm repeat from 0"), NULL, 0, NULL);

	IMAGE img_background;
	IMAGE img_menu;
	ExMessage msg;
	int delta = 1000 / 144;
	DWORD FPS = 144;	
	Player player;
	std::vector<Bullet> bullet_list(3);
	std::vector<Enemy*> enemy_list;

	//游戏背景资源加载
	loadimage(&img_background, _T("img/background.png"));

	//主界面按钮加载
	region_btn_start_game.left = (WINDOW_WIDTH - BUTTON_WIDTH) / 2;
	region_btn_start_game.right = region_btn_start_game.left + BUTTON_WIDTH;
	region_btn_start_game.top = 430;
	region_btn_start_game.bottom = region_btn_start_game.top + BUTTON_HEIGHT;

	
	region_btn_quit_game.left = (WINDOW_WIDTH - BUTTON_WIDTH) / 2;
	region_btn_quit_game.right = region_btn_quit_game.left + BUTTON_WIDTH;
	region_btn_quit_game.top = 550;
	region_btn_quit_game.bottom = region_btn_quit_game.top + BUTTON_HEIGHT;

	StartGameButton btn_start_game = StartGameButton(region_btn_start_game, _T("img/ui_start_idle.png"), _T("img/ui_start_hovered.png"), _T("img/ui_start_pushed.png"));
	QuitGameButton btn_quit_game = QuitGameButton(region_btn_quit_game, _T("img/ui_quit_idle.png"), _T("img/ui_quit_hovered.png"), _T("img/ui_quit_pushed.png"));
	loadimage(&img_menu, _T("img/menu.png"));

	BeginBatchDraw();

	while (running)
	{
		
		DWORD start_time = GetTickCount();

		while (peekmessage(&msg))
		{
			if(is_game_start)
				player.ProcessEvent(msg);
			else
			{
				btn_start_game.ProcessEvent(msg);
				btn_quit_game.ProcessEvent(msg);
			}
		}

		if (is_game_start)
		{
			//玩家位置更新
			player.Move();
			//道具位置更新
			UpdateBullets(bullet_list, player);
			//敌人生成
			TryGenerateEnemy(enemy_list);
			//敌人移动
			for (Enemy* enemy : enemy_list)
			{
				enemy->Move(player);
				if (enemy->CheckPlayerCollision(player))
				{
					static TCHAR text[128];
					_stprintf_s(text, _T("最终得分：%d!"), player.score);
					MessageBox(GetHWnd(), text, _T("GAME OVER"), MB_OK);
					running = false;
					break;
				}
			}
			//敌人受伤判定
			for (Enemy* enemy : enemy_list)
			{
				for (const Bullet bullet : bullet_list)
				{
					if (enemy->CheckBulletCollision(bullet))
					{
						mciSendString(_T("play hit from 0"), NULL, 0, NULL);
						enemy->Hurt();
						player.score++;
					}
				}
			}
			//消除敌人
			DeleteEnemy(enemy_list);
		}
		
		cleardevice();

		//画面渲染
		if (is_game_start)
		{
			//背景渲染
			putimage(0, 0, &img_background);
			//角色渲染
			player.Draw(delta);
			//子弹渲染
			for (Bullet bullet : bullet_list)
				bullet.Draw();
			//敌人渲染
			for (Enemy* enemy : enemy_list)
				enemy->Draw(player, delta);
			//得分渲染
			DrawPlayerScore(player.score);
		}
		else
		{
			//背景渲染
			putimage(0, 0, &img_menu);
			//按钮渲染
			btn_start_game.Draw();
			btn_quit_game.Draw();
		}
		
		FlushBatchDraw();

		DWORD end_time = GetTickCount();//无符号整数
		DWORD delta_time = end_time - start_time;
		
		if (delta_time < 1000 / FPS)
		{
			Sleep(1000 / FPS - delta_time);
		}
	}
	EndBatchDraw();
	delete Atlas_player_left;
	delete Atlas_player_right;
	delete Atlas_enemy_left;
	delete Atlas_enemy_right;
}