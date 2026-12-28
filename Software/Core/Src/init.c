#include "init.h"

/** 
 * @brief Инициализация системы тактирования
*/
void RCC_Init(void){

    MODIFY_REG(RCC->CR, RCC_CR_HSITRIM, 0x80U); 

    //Как только очистили, настраиваем делители частот
    CLEAR_REG(RCC->CFGR);
    while(READ_BIT(RCC->CFGR, RCC_CFGR_SWS) != RESET);
    //Очищаем бит, который отвечает за включение модуля PLL
    CLEAR_BIT(RCC->CR, RCC_CR_PLLON);

    while(READ_BIT(RCC->CR, RCC_CR_PLLRDY) != RESET);
    // Выключаем внешний кварцевый генератор и систему контроля кварцевого генератора
    CLEAR_BIT(RCC->CR, RCC_CR_HSEON | RCC_CR_CSSON);
    // Ждем, пока не произойдет сброс бита, который отвечает за включение HSE
    while (READ_BIT(RCC->CR, RCC_CR_HSERDY) != RESET);
    // Выключаем внешний генератор частоты
    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP);


    // Теперь начинаем настраивать первый регистр RCC_CR
    // Который отвечает за настройку тактового генератора

    // Запускаем внешний кварцевый резонатор
    SET_BIT(RCC->CR, RCC_CR_HSEON); 
    // Ждем, пока он запустится
    while(READ_BIT(RCC->CR, RCC_CR_HSERDY) == RESET);
    // Еще раз очищаем бит, отвечающий за включение
    // внешнего генератора частота, несвязанного
    // с кварцевым резонатором
    CLEAR_BIT(RCC->CR, RCC_CR_HSEBYP); 
    // Ну и запускаем систему контроля частоты
    // кварцевого резонатора
    SET_BIT(RCC->CR, RCC_CR_CSSON);
    // Перед тем, как настраивать модуль PLL
    // То есть устанавливать бит PLLON в 1,
    // надо настроить регистр RCC_PLLCFGR


    // Настройка регистра RCC_PLLCFGR
    // Сначала очищаем регистр
    CLEAR_REG(RCC->PLLCFGR);
    // Говорим, что источником питания PLL будет
    // HSE (кварцевый генератор) - частота 4 МГц
    SET_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLSRC_HSE);
    // Делим входную частоту на 4 (частота 1 МГц)
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLM, 8U << RCC_PLLCFGR_PLLM_Pos);
    // Умножаем частоту на PLL на 360 (частота 360 МГц)
    MODIFY_REG(RCC->PLLCFGR, RCC_PLLCFGR_PLLN_Msk, 360U << RCC_PLLCFGR_PLLN_Pos);
    // Делим получившуюся частоту на 2 (частота 180 МГц) для перефиреции
    CLEAR_BIT(RCC->PLLCFGR, RCC_PLLCFGR_PLLP_Msk);
    // Запускаем модуль PLL!
    SET_BIT(RCC->CR, RCC_CR_PLLON);
    // Ждем запуска PLL
    while(READ_BIT(RCC->CR, RCC_CR_PLLRDY));


    
    // Настройка регистра RCC_CFGR (отвечает за тактирование периферии)
    // Выбираем PLL в качестве системной частоты (System clock)
    // Чтобы это сделать необходимо занести значение 10 в
    // бит RCC_CFGR_SW
    MODIFY_REG(RCC->CFGR, RCC_CFGR_SW, RCC_CFGR_SW_PLL);
    // Теперь настраиваем предделитель шины AHB1
    // В нашем случае делим на 1, так как делить частоту нет 
    // необходимости
    MODIFY_REG(RCC->CFGR, RCC_CFGR_HPRE, RCC_CFGR_HPRE_DIV1); 
    // Теперь настраиваем предделитель для шины APB1 
    // В нашем случае мы захотели поделить на 4 (45 МГц), т. к. на эту шину нельзя подавать большую частоту
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE1, RCC_CFGR_PPRE1_DIV4);
    // Теперь настраиваем частоту для шины APB2.
    // В нашем случае делим на 2 (90 МГц), т. к. на эту шину нельзя подавать большую частоту
    MODIFY_REG(RCC->CFGR, RCC_CFGR_PPRE2, RCC_CFGR_PPRE2_DIV2); 

    // Последнее, что надо настроить - количество циклов задержки при 
    // обращении к FLASH-памяти.
    // Так как напряжение на контроллере 3.3 В, а частота HCLK 
    // (которая, как я понял, численно равна системной частоте) 180 МГц,
    // то нам надо установить 5 wait states (6 CPU циклов задержки)
    MODIFY_REG(FLASH->ACR, FLASH_ACR_LATENCY, FLASH_ACR_LATENCY_5WS);
}

/**
 * @brief Настройка системного таймера
 */
void SysTick_Init(void){
    // На всякий случай отключаем таймер
    CLEAR_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);
    //Разрешаем генерерировать прерывания 
    SET_BIT(SysTick->CTRL, SysTick_CTRL_TICKINT_Msk);
    // Устанавливаем источник тактирования
    // AHB без деления
    SET_BIT(SysTick->CTRL, SysTick_CTRL_CLKSOURCE_Msk);SET_BIT(SysTick->CTRL, SysTick_CTRL_CLKSOURCE_Msk);
    // Устанавливаем начальное значение таймера
    // Так как частота AHB составляет 180 МГц, а
    // мы хотим, чтобы частота срабатываниия таймемра
    // была, например, 1 кГц, мы должны
    // установить значение 180 000 - 1
    MODIFY_REG(SysTick->LOAD, SysTick_LOAD_RELOAD_Msk, 179999 << SysTick_LOAD_RELOAD_Pos);
    // Очищаем текущее значение таймера, а вместе
    // с этим очищает и флаг COUNTFLAG в
    // регистре STK_CTRL
    SET_BIT(SysTick->CTRL, SysTick_CTRL_ENABLE_Msk);
}

/**
  * @brief Настройка тактирования периферии GPIO
  */
void GPIO_Init(void){
    // Включаем тактирование портов A, B, C
    SET_BIT(RCC->AHB1ENR, RCC_AHB1ENR_GPIOAEN | RCC_AHB1ENR_GPIOBEN | RCC_AHB1ENR_GPIOCEN);
    
    // Настраиваем светодиоды на выход
    MODIFY_REG(GPIOB->MODER, GPIO_MODER_MODER2_Msk, GPIO_MODER_MODER2_0);   // PB2  - Индикация состояния системы
    MODIFY_REG(GPIOB->MODER, GPIO_MODER_MODER5_Msk, GPIO_MODER_MODER5_0);   // PB5  - Автоматический режим
    MODIFY_REG(GPIOB->MODER, GPIO_MODER_MODER6_Msk, GPIO_MODER_MODER6_0);   // PB6  - Ручной режим
    MODIFY_REG(GPIOB->MODER, GPIO_MODER_MODER8_Msk, GPIO_MODER_MODER8_0);   // PB8  - Защитный режим
    MODIFY_REG(GPIOB->MODER, GPIO_MODER_MODER9_Msk, GPIO_MODER_MODER9_0);   // PB9  - Режим настройки
    
    // Настраиваем кнопки на вход
    CLEAR_BIT(GPIOB->MODER, GPIO_MODER_MODER0_Msk);                         // PB0  - Кнопка 1
    CLEAR_BIT(GPIOB->MODER, GPIO_MODER_MODER1_Msk);                         // PB1  - Кнопка 2

    // Настройка каналов АЦП
    MODIFY_REG(GPIOA->MODER, GPIO_MODER_MODER3_Msk, GPIO_MODER_MODER3_0 | GPIO_MODER_MODER3_1);   // PA3 - фоторезистор
    MODIFY_REG(GPIOC->MODER, GPIO_MODER_MODER0_Msk, GPIO_MODER_MODER0_0 | GPIO_MODER_MODER0_1);   // PC0 - потенциометр 1 (для ручного режима)
    MODIFY_REG(GPIOC->MODER, GPIO_MODER_MODER3_Msk, GPIO_MODER_MODER3_0 | GPIO_MODER_MODER3_1);   // PC3 - потенциометр 2 (для изменения параметров)

    // Регистр OTYPER для светодиодов в Push-Pull
    CLEAR_BIT(GPIOB->OTYPER, GPIO_OTYPER_OT2);
    CLEAR_BIT(GPIOB->OTYPER, GPIO_OTYPER_OT5);
    CLEAR_BIT(GPIOB->OTYPER, GPIO_OTYPER_OT6);
    CLEAR_BIT(GPIOB->OTYPER, GPIO_OTYPER_OT8);
    CLEAR_BIT(GPIOB->OTYPER, GPIO_OTYPER_OT9);

    // Настраиваем скорость работы каждого светодиода. Средняя скорость - 01
    MODIFY_REG(GPIOB->OSPEEDR, GPIO_OSPEEDR_OSPEED2_Msk, GPIO_OSPEEDR_OSPEED2_0);
    MODIFY_REG(GPIOB->OSPEEDR, GPIO_OSPEEDR_OSPEED5_Msk, GPIO_OSPEEDR_OSPEED5_0);
    MODIFY_REG(GPIOB->OSPEEDR, GPIO_OSPEEDR_OSPEED6_Msk, GPIO_OSPEEDR_OSPEED6_0);
    MODIFY_REG(GPIOB->OSPEEDR, GPIO_OSPEEDR_OSPEED8_Msk, GPIO_OSPEEDR_OSPEED8_0);
    MODIFY_REG(GPIOB->OSPEEDR, GPIO_OSPEEDR_OSPEED9_Msk, GPIO_OSPEEDR_OSPEED9_0);

    // Убираем подтягивающие резисторы как у светодиодов
    // У кнопок ставим стягивающие  резисторы (Pull Down)
    CLEAR_BIT(GPIOB->PUPDR, GPIO_PUPDR_PUPD2_Msk);
    CLEAR_BIT(GPIOB->PUPDR, GPIO_PUPDR_PUPD5_Msk);
    CLEAR_BIT(GPIOB->PUPDR, GPIO_PUPDR_PUPD6_Msk);
    CLEAR_BIT(GPIOB->PUPDR, GPIO_PUPDR_PUPD8_Msk);
    CLEAR_BIT(GPIOB->PUPDR, GPIO_PUPDR_PUPD9_Msk);

    //Стягивающие резисторы для кнопок
    MODIFY_REG(GPIOB->PUPDR, GPIO_PUPDR_PUPD0_Msk, GPIO_PUPDR_PUPD0_1);
    MODIFY_REG(GPIOB->PUPDR, GPIO_PUPDR_PUPD1_Msk, GPIO_PUPDR_PUPD1_1);

    //Выход ШИМ для сервопривода на PA6 (TIM3_CH1 -> AF2)
    MODIFY_REG(GPIOA->MODER, GPIO_MODER_MODER6_Msk, GPIO_MODER_MODER6_1);        // Режим альтернативной функции (10)
    MODIFY_REG(GPIOA->AFR[0], GPIO_AFRL_AFSEL6_Msk, 2U << GPIO_AFRL_AFSEL6_Pos); // AF2 (TIM3)

 }

/**
 * @brief Настройка работы DMA
 */
void DMA_Init(void){
    // С ADC1, который используется в работе, читает информацию только DMA2,
    // поэтому необходимо включить тактирование DMA
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA2EN;

    // Считывание данных будет происходит по потоку 0 (Stream 0)
    // Перед настройкой канала, его необходимо сначала отключить
    CLEAR_BIT(DMA2_Stream0->CR, DMA_SxCR_EN);
    while(READ_BIT(DMA2_Stream0->CR, DMA_SxCR_EN) != RESET);

    // Сбрасываем все флаги прерываний для Stream0
    DMA2->LIFCR = DMA_LIFCR_CTCIF0 | DMA_LIFCR_CHTIF0 | 
                  DMA_LIFCR_CTEIF0 | DMA_LIFCR_CDMEIF0 | DMA_LIFCR_CFEIF0;

    // Указываем адреса обработки и количество данных 
    DMA2_Stream0->PAR = (uint32_t)&(ADC1->DR);  // Адрес периферии (регистр, в котором хранится результат преобразований АЦП)
    DMA2_Stream0->M0AR = (uint32_t)&adc_buf;     // Адрес буфера в памяти (куда записывать данные)
    DMA2_Stream0->NDTR = 3;                     // Количество данных для отправки (1 - фоторезистор, 2 - потенциометр 1, 3 - потенциометр 2)

    // Настройка регистра управления CR
    DMA2_Stream0->CR = 
        (0U << DMA_SxCR_CHSEL_Pos)  |   // Выбор канала 0 для чтения ADC1
        DMA_SxCR_MSIZE_0            |   // Размер отправляемых данных в памяти - 16 бит
        DMA_SxCR_PSIZE_0            |   // Размер получаемых данных с периферии (АЦП) - 16 бит
        DMA_SxCR_MINC               |   // Включаем режим инкрементирования сигнала для последовательной записи значений в массив
        DMA_SxCR_CIRC               |   // Запускаем циклический режим. Если данных нет, DMA переходит в режим ожидания
        DMA_SxCR_TCIE;                  // Включаем прерывание при полной передаче данных
        // Примечание: DIR[1:0] = 00 (Peripheral-to-memory) стоит по умолчанию
        // PINC = 0 (адрес ADC1->DR не меняется) стоит по умолчанию

    // Включение потока 0 у DMA2
    DMA2_Stream0->CR |= DMA_SxCR_EN;
    }

/**
*   @brief Настройка регистров прерывания
*/
void ITR_Init(void){
    // Необходимо включить тактирование периферии SYSCFG,
    // данная периферия получает тактирование от шины APB2.
    // Включаем периферию SYSCFG!
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_SYSCFGEN); 
    // Так как именно на этой периферии находится регистр
    // SYSCFG_EXTICR, который отвечает за нужный мультиплексор прерываний
    // Больше про этот регистр можно прочитать на странице 294 в мануале
    // а если кратенько, тот внутри каждого такого регистра можно настроить пин
    // одного номера для каждого порта. Короче, проще в мануале посмотреть

    //Настройка прерываний кнопок PB0 и PB1
    MODIFY_REG(SYSCFG->EXTICR[0], SYSCFG_EXTICR1_EXTI0_Msk | SYSCFG_EXTICR1_EXTI1_Msk, SYSCFG_EXTICR1_EXTI0_PB | SYSCFG_EXTICR1_EXTI1_PB);


    // Теперь можно настраивать регистры EXTI
    // Сначала настраивается маскирование в регистре EXTI_IMR для пинов 12, 13, 15
    SET_BIT(EXTI->IMR, EXTI_IMR_MR0);
    SET_BIT(EXTI->IMR, EXTI_IMR_MR1);

    // Затем настраиваем детектор пока что только для фронта, потому что прерывание будет
    // возникать только при нажатии на кнопку для нивелирования дребезга
    SET_BIT(EXTI->RTSR, EXTI_RTSR_TR0);
    SET_BIT(EXTI->RTSR, EXTI_RTSR_TR1);
  
    // Настраиваем кнопку PC13 (Manual) на спад
    SET_BIT(EXTI->FTSR, EXTI_FTSR_TR0);
    SET_BIT(EXTI->FTSR, EXTI_FTSR_TR1);


    

    // После настройки внешнего контроллера прерываний
    // переходим к настройке регистров внутреннего контроллера
    // прерываний NVIC
    NVIC_SetPriority(DMA2_Stream0_IRQn, NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 0, 0)); // АЦП + DMA
    NVIC_SetPriority(EXTI0_IRQn,        NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 1, 0)); // Кнопка 1 (PB0)
    NVIC_SetPriority(EXTI1_IRQn,        NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 1, 0)); // Кнопка 2 (PB1)
    NVIC_SetPriority(TIM3_IRQn,         NVIC_EncodePriority(NVIC_GetPriorityGrouping(), 2, 0)); // Плавный шаг ШИМ


    // Сбрасываем флаги, которые могли появиться при подаче питания
    EXTI->PR = EXTI_PR_PR0 | EXTI_PR_PR1;

    //Делаем прерывание активным
    NVIC_EnableIRQ(DMA2_Stream0_IRQn);
    NVIC_EnableIRQ(EXTI0_IRQn);
    NVIC_EnableIRQ(EXTI1_IRQn);
    NVIC_EnableIRQ(TIM3_IRQn);
}

/**
 * @brief Настройка работы АЦП
 * */
void ADC_Init(void){
    // Включаем тактирование АЦП (ADC1)
    RCC->APB2ENR |= RCC_APB2ENR_ADC1EN;

    // Настройка предделителя на АЦп (не более 36 МГц)
    // При максимальной частоте шины APB2 90 МГц, то предделитель должен быть равен 4 (22,5 МГц)
    MODIFY_REG(ADC->CCR, ADC_CCR_ADCPRE_Msk, ADC_CCR_ADCPRE_0);

    // Настраиваем время выборки (Sample Time)
    // Возьмем 84 цикла. С системными тактами получается 96 циклов
    // Канал 3 (PA3) настраивается в регистре SMPR2
    MODIFY_REG(ADC1->SMPR2, ADC_SMPR2_SMP3_Msk, 4U << ADC_SMPR2_SMP3_Pos);
    // Каналы 10 (PC0) и 13 (PC3) настраиваются в регистре SMPR1
    MODIFY_REG(ADC1->SMPR1, ADC_SMPR1_SMP10_Msk | ADC_SMPR1_SMP13_Msk, 
               (4U << ADC_SMPR1_SMP10_Pos) | (4U << ADC_SMPR1_SMP13_Pos));


    // Настраиваем количество преобразований: N - 1
    MODIFY_REG(ADC1->SQR1, ADC_SQR1_L, 2U << ADC_SQR1_L_Pos);

    //Задаём порядок опроса каналов:
    // 1-й (SQ1): канал 3  (PA3 — фоторезистор)        -> adc_buf[0]
    // 2-й (SQ2): канал 10 (PC0 — потенциометр 1)      -> adc_buf[1]
    // 3-й (SQ3): канал 13 (PC3 — потенциометр 2)      -> adc_buf[2]
    ADC1->SQR3 = (3U << ADC_SQR3_SQ1_Pos) | (10U << ADC_SQR3_SQ2_Pos) | (13U << ADC_SQR3_SQ3_Pos);

    // Настраиваем режим сканирование: опрос всех каналов в указанном порядке
    ADC1->CR1 = ADC_CR1_SCAN;

    // Устанавливаем разрешение на работу с DMA и продолжение запросов DMA
    ADC1->CR2 = ADC_CR2_DMA | ADC_CR2_DDS | 
        (6U << ADC_CR2_EXTSEL_Pos)        |     // Запуск преобразования: 0110 = TIM2_TRGO
        ADC_CR2_EXTEN_0;                        // Разрешаем внешний запуск по фронту
    
    // Включаем АЦП
    ADC1->CR2 |= ADC_CR2_ADON;
}

/**
 * @brief Настройка таймера TIM2 для запуска преобразований на АЦП
 */
void TIM2_Init(void){
    // Включаем тактирование таймера TIM2
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

    // Останавливаем таймер перед найстройкой
    CLEAR_BIT(TIM2->CR1, TIM_CR1_CEN);

    // Настройка предделителя: SYSCLK = 180 МГЦ
    // На APB2 приходит 45 МГц, следовательно, частота TIM2 - 90 МГц
    // Устанавливаем предделитель на 90, а значение в ARR - 999
    TIM2->PSC = 90 - 1;
    TIM2->ARR = 1000 - 1;

    // Настраиваем выходной триггер на генерацию события (Event)
    MODIFY_REG(TIM2->CR2, TIM_CR2_MMS, TIM_CR2_MMS_1);

    // Генерируем программное событие, чтобы установлены значения
    // предделителя и ARR подгрузились
    TIM2->EGR |= TIM_EGR_UG;

    // Запуск таймера
    TIM2->CR1 |= TIM_CR1_CEN;
}
 
/**
 * @brief Настройка таймера TIM3 для формирования ШИМ сервопривода SG90 (50 Гц / 20 мс)
 */
void TIM3_Init(void){
    // 1. Включаем тактирование таймера TIM3 (шина APB1, частота таймера = 90 МГц)
    RCC->APB1ENR |= RCC_APB1ENR_TIM3EN;

    // 2. Останавливаем таймер перед настройкой
    CLEAR_BIT(TIM3->CR1, TIM_CR1_CEN);

    // 3. Настраиваем частоту 50 Гц (период 20 мс) с шагом счёта 1 мкс:
    // 90 МГц / 90 = 1 МГц (1 тик таймера = 1 мкс)
    TIM3->PSC = 90 - 1;
    // Считаем до 20 000 мкс = 20 мс (период ШИМ для сервопривода)
    TIM3->ARR = 20000 - 1;

    // 4. Начальная длительность импульса = 0 (ШИМ снят, сервопривод остановлен)
    TIM3->CCR1 = 0;

    // 5. Настраиваем 1-й канал (CH1) в режим ШИМ (PWM Mode 1 = 110) и включаем предзагрузку
    MODIFY_REG(TIM3->CCMR1, TIM_CCMR1_OC1M_Msk | TIM_CCMR1_OC1PE_Msk, 
               (6U << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE);

    // 6. Разрешаем вывод сигнала с канала 1 на физическую ножку PA6
    SET_BIT(TIM3->CCER, TIM_CCER_CC1E);

    // 7. Разрешаем прерывание по переполнению (каждые 20 мс) для плавного шага угла
    SET_BIT(TIM3->DIER, TIM_DIER_UIE);

    // 8. Принудительно загружаем PSC и ARR в рабочие регистры и запускаем таймер
    TIM3->EGR |= TIM_EGR_UG;
    TIM3->CR1 |= TIM_CR1_CEN;
}






