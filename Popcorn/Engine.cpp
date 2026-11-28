#include "Engine.h"

// AsEngine
//------------------------------------------------------------------------------------------------------------
AsEngine::AsEngine()
: Game_State(EGame_State::Lost_Ball), Rest_Distance(0.0), Life_Count(AsConfig::Initial_Life_Count), Modules{}
{
}
//------------------------------------------------------------------------------------------------------------
void AsEngine::Init_Engine(HWND hwnd)
{// Настройка игры при старте

	int index;

	SYSTEMTIME sys_time;
	FILETIME file_time;

	GetSystemTime(&sys_time);
	SystemTimeToFileTime(&sys_time, &file_time);

	srand(file_time.dwLowDateTime);

	AsConfig::Hwnd = hwnd;

	AActive_Brick_Red_Blue::Setup_Colors();

	Level.Init();
	Platform.Init(&Ball_Set, &Laser_Beam_Set);

	AFalling_Letter::Init();

	ABall::Hit_Checker_List.Add_Hit_Checker(&Border);
	ABall::Hit_Checker_List.Add_Hit_Checker(&Level);
	ABall::Hit_Checker_List.Add_Hit_Checker(&Platform);

	ALaser_Beam::Hit_Checker_List.Add_Hit_Checker(&Level);

	Level.Set_Current_Level(AsLevel::Level_01);

	//Ball.Set_State(EBall_State::Normal, Platform.X_Pos + Platform.Width / 2);
	//Platform.Set_State(EPS_Normal);
	//Platform.Set_State(EPlatform_State::Laser);

	Platform.Redraw_Platform();
	int expl_size = static_cast<int>(AsConfig::Brick_Width * AsConfig::Global_Scale * 3);
	Decoder.LoadBMP("E:\\Work_code\\Popcorn_part_23\\Popcorn\\Popcorn\\explsn.bmp", expl_size, expl_size);

	SetTimer(AsConfig::Hwnd, Timer_ID, 1000 / AsConfig::FPS, 0);

	// Modules
	memset(Modules, 0, sizeof(Modules) );
	index = 0;

	Add_Next_Module(index, &Level);
	Add_Next_Module(index, &Border);
	Add_Next_Module(index, &Platform);
	Add_Next_Module(index, &Ball_Set);
	Add_Next_Module(index, &Laser_Beam_Set);
}
//------------------------------------------------------------------------------------------------------------
void AsEngine::Draw_Frame(HDC hdc, RECT &paint_area)
{// Отрисовка экрана игры
	// 1. Создаем ЛОКАЛЬНУЮ временную кисть зеленого цвета (из RGB компонентов класса)
	HBRUSH local_bg_brush = CreateSolidBrush(RGB(AsConfig::BG_Color.R, AsConfig::BG_Color.G, AsConfig::BG_Color.B));

	// 2. Заливаем экран этой локальной кистью
	FillRect(hdc, &paint_area, local_bg_brush);

	// 3. СРАЗУ уничтожаем локальную кисть.
	DeleteObject(local_bg_brush);
	int i;

	SetGraphicsMode(hdc, GM_ADVANCED);

	for (i = 0; i < AsConfig::Max_Modules_Count; i++)
		if (Modules[i] != 0)
			Modules[i]->Clear(hdc, paint_area);

	for (i = 0; i < AsConfig::Max_Modules_Count; i++)
		if (Modules[i] != 0)
		
			Modules[i]->Draw(hdc, paint_area);
		
			
	
	for (int z = AsConfig::Level_Height - 1; z >= 0; z--)
	{
		for (int x = 0; x < AsConfig::Level_Width; x++)
		{
			if (!AsLevel::Exploding[z][x])
				continue;
			int brick_w = AsConfig::Brick_Width * AsConfig::Global_Scale;
			int brick_h = AsConfig::Brick_Height * AsConfig::Global_Scale;

			int screen_x = (AsConfig::Level_X_Offset + x * AsConfig::Cell_Width) * AsConfig::Global_Scale + (brick_w - Decoder.Width) / 2;
			int screen_y = (AsConfig::Level_Y_Offset + z * AsConfig::Cell_Height) * AsConfig::Global_Scale + (brick_h - Decoder.Height) / 2;

			Decoder.Draw(hdc, screen_x, screen_y);
		}
	}
		
	UpdateWindow(AsConfig::Hwnd);
}
//------------------------------------------------------------------------------------------------------------
int AsEngine::On_Key(EKey_Type key_type, bool key_down)
{
	switch (key_type)
	{
	case EKey_Type::Left:
		Platform.Move(true, key_down);
		break;


	case EKey_Type::Right:
		Platform.Move(false, key_down);
		break;


	case EKey_Type::Space:
		Platform.On_Space_Key(key_down);
		break;
	}

	return 0;
}
//------------------------------------------------------------------------------------------------------------
int AsEngine::On_Timer()
{
	++AsConfig::Current_Timer_Tick;

	switch (Game_State)
	{
	case EGame_State::Test_Ball:
		Ball_Set.Set_For_Test();
		Game_State = EGame_State::Play_Level;
		break;


	case EGame_State::Play_Level:
		Play_Level();
		break;


	case EGame_State::Lost_Ball:
		if (Platform.Has_State(EPlatform_Substate_Regular::Missing) )
			Restart_Level();
		break;


	case EGame_State::Restart_Level:
		if (Platform.Has_State(EPlatform_Substate_Regular::Ready) )
		{
			Game_State = EGame_State::Play_Level;
			Ball_Set.Set_On_Platform(Platform.Get_Middle_Pos() );
			//Platform.Set_State(EPS_Glue_Init);
		}
		break;
	}

	Act();

	return 0;
}
//------------------------------------------------------------------------------------------------------------
void AsEngine::Restart_Level()
{
	Game_State = EGame_State::Restart_Level;
	Border.Open_Gate(7, true);
	Border.Open_Gate(5, false);
}
//------------------------------------------------------------------------------------------------------------
void AsEngine::Play_Level()
{
	Advance_Movers();

	if (Ball_Set.All_Balls_Are_Lost() )
	{// Потеряли все мячики

		Game_State = EGame_State::Lost_Ball;
		Level.Stop();
		Platform.Set_State(EPlatform_State::Meltdown);
	}
	else
		Ball_Set.Accelerate();

	if (Ball_Set.Is_Test_Finished() )
		Game_State = EGame_State::Test_Ball;
}
//------------------------------------------------------------------------------------------------------------
void AsEngine::Advance_Movers()
{
	int i;
	double curr_speed, max_speed = 0.0;

	// 1. Получаем максимальную скорость движущихся объектов
	for (i = 0; i < AsConfig::Max_Movers_Count; i++)
	{
		if (Modules[i] != 0)
		{
			Modules[i]->Begin_Movement();

			curr_speed = fabs(Modules[i]->Get_Speed() );

			if (curr_speed > max_speed)
				max_speed = curr_speed;
		}
	}


	// 2. Смещаем все движущиеся объекты
	Rest_Distance += max_speed;

	while (Rest_Distance > 0.0)
	{
		for (i = 0; i < AsConfig::Max_Movers_Count; i++)
			if (Modules[i] != 0)
				Modules[i]->Advance(max_speed);

		Rest_Distance -= AsConfig::Moving_Step_Size;
	}


	// 3. Заканчиваем все движения на этом кадре
	for (i = 0; i < AsConfig::Max_Movers_Count; i++)
		if (Modules[i] != 0)
			Modules[i]->Finish_Movement();
}
//------------------------------------------------------------------------------------------------------------
void AsEngine::Act()
{
	int i;
	int index = 0;
	AFalling_Letter *falling_letter;

	// 1. Выполняем все действия
	for (i = 0; i < AsConfig::Max_Modules_Count; i++)
		if (Modules[i] != 0)
			Modules[i]->Act();

	// 2. Ловим падающие буквы
	while (Level.Get_Next_Falling_Letter(index, &falling_letter) )
	{
		if (Platform.Hit_By(falling_letter) )
			On_Falling_Letter(falling_letter);
	}

	// 3. Рестарт уровня (если надо)
	if (Game_State == EGame_State::Restart_Level)
		if (Border.Is_Gate_Opened(AsConfig::Gates_Count - 1) )
			Platform.Set_State(EPlatform_State::Rolling);

	for (int z = 0; z < AsConfig::Level_Height; z++)
	{
		for (int x = 0; x < AsConfig::Level_Width; x++)
		{
			if (!AsLevel::Exploding[z][x])
				continue;

			// 1. Вычисляем экранный прямоугольник взрыва
			int brick_w = AsConfig::Brick_Width * AsConfig::Global_Scale;
			int brick_h = AsConfig::Brick_Height * AsConfig::Global_Scale;

			int screen_x = (AsConfig::Level_X_Offset + x * AsConfig::Cell_Width) * AsConfig::Global_Scale + (brick_w - Decoder.Width) / 2;
			int screen_y = (AsConfig::Level_Y_Offset + z * AsConfig::Cell_Height) * AsConfig::Global_Scale + (brick_h - Decoder.Height) / 2;

			RECT expl_rect;
			expl_rect.left = screen_x;
			expl_rect.top = screen_y;
			expl_rect.right = screen_x + Decoder.Width;
			expl_rect.bottom = screen_y + Decoder.Height;

			// 2. Уменьшаем таймер на каждом тике игры
			Level.Explosion_Timer[z][x]--;

			if (Level.Explosion_Timer[z][x] <= 0)
				AsLevel::Exploding[z][x] = false; // Гасим флаг ДО перерисовки

			// 3. Приказываем Windows перерисовать этот участок экрана.
			// На следующем кадре Draw_Frame зальёт expl_rect фоном, а так как
			//Exploding[z][x] уже false, взрыв заново не нарисуется и чисто исчезнет.
			InvalidateRect(AsConfig::Hwnd, &expl_rect, FALSE);
		}
	}
}
//------------------------------------------------------------------------------------------------------------
void AsEngine::On_Falling_Letter(AFalling_Letter *falling_letter)
{
	switch (falling_letter->Letter_Type)
	{
	case ELetter_Type::O:  // "Отмена"
		Platform.Set_State(EPlatform_Substate_Regular::Normal);
		break;  //!!! Пока отменяется только клей!

	case ELetter_Type::I:  // "Инверсия"
		Ball_Set.Inverse_Balls();
		Platform.Set_State(EPlatform_Substate_Regular::Normal);
		break;

	case ELetter_Type::C:  // "Скорость"
		Ball_Set.Reset_Speed();
		Platform.Set_State(EPlatform_Substate_Regular::Normal);
		break;

	//case ELetter_Type::M:  // "Монстры"

	case ELetter_Type::G:  // "Жизнь"
		if (Life_Count < AsConfig::Max_Life_Count)
			++Life_Count;  //!!! Отобразить на индикаторе!
		Platform.Set_State(EPlatform_Substate_Regular::Normal);
		break;

	case ELetter_Type::K:  // "Клей"
		Platform.Set_State(EPlatform_State::Glue);
		break;

	case ELetter_Type::W:  // "Шире"
		Platform.Set_State(EPlatform_State::Expanding);
		break;

	case ELetter_Type::T:  // "Три"
		Platform.Set_State(EPlatform_Substate_Regular::Normal);
		Ball_Set.Triple_Balls();
		break;

	case ELetter_Type::L:  // "Лазер"
		Platform.Set_State(EPlatform_State::Laser);
		break;

	case ELetter_Type::P:  // "Пол"
		AsConfig::Level_Has_Floor = true;
		Border.Redraw_Floor();
		//!!! Отобразить на индикаторе!
		Platform.Set_State(EPlatform_Substate_Regular::Normal);
		break;

	//case ELetter_Type::Plus:  // Переход на следующий уровень
	default:
		AsConfig::Throw();
	}

	falling_letter->Finalize();
}
//------------------------------------------------------------------------------------------------------------
void AsEngine::Add_Next_Module(int &index, AGame_Object *game_obj)
{
	if (index >= 0 && index < AsConfig::Max_Modules_Count)
		Modules[index++] = game_obj;
	else
		AsConfig::Throw();
}
//------------------------------------------------------------------------------------------------------------
