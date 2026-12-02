#include "window_action_list.h"
#include "pebble.h"
#include "window_status.h"
#include "../../../../../../.pebble-sdk/SDKs/current/sdk-core/pebble/basalt/include/pebble_fonts.h"
#include "commons/connection/bucket_sync.h"
#include "../connection/packets.h"
#include "commons/bytes.h"
#include "commons/connection/bluetooth.h"
#include "layers/status_bar.h"

typedef struct
{
    uint16_t id;
    uint8_t target_directory;
    uint8_t flags;
    char title[15];
} ActionItem;

typedef struct
{
    uint8_t count;
    ActionItem data[13];
} ActionListBucket;

typedef struct
{
    uint8_t directory_id;
    MenuLayer* menu;
    ActionListBucket current_menu_data;
    CustomStatusBarLayer* status_bar;
} WindowActionList;

static ActionItem last_starting_task;

static void load_menu(WindowActionList* window);
static void configure_buttons(void* context);

static GFont cell_font;
static int16_t cell_size;
static int16_t cell_vertical_padding;
static const int16_t CELL_HORIZONTAL_PADDING = 8;

static uint16_t menu_get_num_rows_callback(MenuLayer* me, uint16_t section_index, void* data)
{
    return ((WindowActionList*)data)->current_menu_data.count;
}

// ReSharper disable once CppParameterMayBeConstPtrOrRef
static int16_t menu_get_cell_height_callback(MenuLayer* me, MenuIndex* cell_index, void* data)
{
    return cell_size;
}

// ReSharper disable once CppParameterMayBeConstPtrOrRef
static void menu_draw_row_callback(GContext* ctx, const Layer* cell_layer, MenuIndex* cell_index, void* data)
{
    const int16_t row = cell_index->row;
    GRect box = layer_get_bounds(cell_layer);
    const char* text = ((WindowActionList*)data)->current_menu_data.data[row].title;

    box.origin.x += CELL_HORIZONTAL_PADDING;
    box.origin.y += cell_vertical_padding;
    box.size.w -= CELL_HORIZONTAL_PADDING * 2;
    box.size.h -= cell_vertical_padding * 2;

    graphics_draw_text(ctx, text, cell_font, box, GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
    // menu_cell_basic_draw(ctx, cell_layer, ((WindowActionList*)data)->current_menu_data.data[row].title, NULL, NULL);
}

static void bucket_update_callback(BucketMetadata bucket_metadata, void* context)
{
    WindowActionList* window_action_list = context;

    if (window_action_list->directory_id == bucket_metadata.id)
    {
        load_menu(context);
    }
}


// ReSharper disable once CppParameterMayBeConstPtrOrRef
static void window_load(Window* window)
{
    WindowActionList* window_action_list = window_get_user_data(window);
    window_action_list->current_menu_data.count = 0;

    Layer* window_layer = window_get_root_layer(window);
    const GRect screen_bounds = layer_get_bounds(window_layer);
    window_action_list->status_bar = custom_status_bar_layer_create(screen_bounds);
    const GRect status_bar_bounds = layer_get_bounds(window_action_list->status_bar->layer);

    window_action_list->menu = menu_layer_create(
        GRect(
            0,
            status_bar_bounds.size.h,
            screen_bounds.size.w,
            screen_bounds.size.h - status_bar_bounds.size.h
        )
    );

    menu_layer_set_callbacks(window_action_list->menu,
                             window_action_list,
                             (MenuLayerCallbacks)
    {
        .get_num_rows = menu_get_num_rows_callback,
        .draw_row = menu_draw_row_callback,
        .get_cell_height = menu_get_cell_height_callback
    });

    layer_add_child(window_layer, menu_layer_get_layer(window_action_list->menu));
    layer_add_child(window_layer, window_action_list->status_bar->layer);

    window_set_click_config_provider_with_context(window, configure_buttons, window_action_list);

    const PreferredContentSize content_size = preferred_content_size();

    if (content_size == PreferredContentSizeExtraLarge)
    {
        cell_font = fonts_get_system_font(FONT_KEY_GOTHIC_28_BOLD);
        cell_size = 45;
        cell_vertical_padding = 4;
    }
    else if (content_size == PreferredContentSizeLarge)
    {
        cell_font = fonts_get_system_font(FONT_KEY_GOTHIC_24_BOLD);
        cell_size = 40;
        cell_vertical_padding = 4;
    }
    else
    {
        cell_font = fonts_get_system_font(FONT_KEY_GOTHIC_18_BOLD);
        cell_size = 30;
        cell_vertical_padding = 2;
    }
}

static void window_unload(Window* window)
{
    const WindowActionList* window_action_list = window_get_user_data(window);
    menu_layer_destroy(window_action_list->menu);
    window_destroy(window);
}

static void window_show(Window* window)
{
    WindowActionList* window_action_list = window_get_user_data(window);
    bucket_sync_set_bucket_data_change_callback(bucket_update_callback, window_action_list);
    custom_status_bar_set_active(window_action_list->status_bar, true);
    load_menu(window_action_list);
}

static void window_hide(Window* window)
{
    const WindowActionList* window_action_list = window_get_user_data(window);
    custom_status_bar_set_active(window_action_list->status_bar, false);
    bucket_sync_clear_bucket_data_change_callback(bucket_update_callback, (void*)window_action_list);
}

static void on_button_up_pressed(ClickRecognizerRef recognizer, void* context)
{
    const WindowActionList* window_action_list = context;
    MenuLayer* menu_layer = window_action_list->menu;
    const MenuIndex index = menu_layer_get_selected_index(menu_layer);

    if (index.row == 0)
    {
        const uint8_t last_index = window_action_list->current_menu_data.count - 1;
        menu_layer_set_selected_index(
            menu_layer,
            (MenuIndex)
        {
            .row = last_index,
            .section = 0
        }
        ,
        MenuRowAlignCenter,
            true
        );
    }
    else
    {
        menu_layer_set_selected_index(
            menu_layer,
            (MenuIndex)
        {
            .row = index.row - 1,
            .section = 0
        }
        ,
        MenuRowAlignCenter,
            true
        );
    }
}

static void on_button_down_pressed(ClickRecognizerRef recognizer, void* context)
{
    const WindowActionList* window_action_list = context;
    MenuLayer* menu_layer = window_action_list->menu;
    const MenuIndex index = menu_layer_get_selected_index(menu_layer);
    const uint8_t last_index = window_action_list->current_menu_data.count - 1;

    if (index.row == last_index)
    {
        menu_layer_set_selected_index(
            menu_layer,
            (MenuIndex)
        {
            .row = 0,
            .section = 0
        },
            MenuRowAlignCenter,
            true
        );
    }
    else
    {
        menu_layer_set_selected_index(menu_layer, (MenuIndex)
                                      {
                                          .row = index.row + 1,
                                          .section = 0
                                      },
                                      MenuRowAlignCenter,
                                      true
        );
    }
}

static void on_task_starting_result(bool success)
{
    if (success)
    {
        vibes_short_pulse();

        if ((last_starting_task.flags & 0x02) == 0)
        {
            window_stack_pop_all(true);
        }
    }
    else
    {
        vibes_double_pulse();
    }
}

static void voice_callback(DictationSession* session, DictationSessionStatus status, char* transcription, void* context)
{
    const WindowActionList* window_action_list = context;
    const MenuLayer* menu_layer = window_action_list->menu;
    const MenuIndex index = menu_layer_get_selected_index(menu_layer);
    const ActionItem* selected_item = &window_action_list->current_menu_data.data[index.row];

    if (status == DictationSessionStatusSuccess)
    {
        send_trigger_action(selected_item->id, selected_item->title, transcription);
    }

    dictation_session_destroy(session);
}

static void trigger_voice_parameter(void* context)
{
    DictationSession* session = dictation_session_create(300, voice_callback, context);

    if (session == NULL)
    {
        vibes_double_pulse();
        return;
    }

    const bool start_success = dictation_session_start(session);

    if (!start_success)
    {
        vibes_double_pulse();
    }
}

static void on_button_select_pressed(ClickRecognizerRef recognizer, void* context)
{
    const WindowActionList* window_action_list = context;
    const MenuLayer* menu_layer = window_action_list->menu;
    const MenuIndex index = menu_layer_get_selected_index(menu_layer);

    const ActionItem* selected_item = &window_action_list->current_menu_data.data[index.row];
    if (selected_item->target_directory != 0)
    {
        window_action_list_show(selected_item->target_directory);
    }
    else
    {
        last_starting_task = *selected_item;
        bluetooth_register_sending_finish(on_task_starting_result);
        if ((selected_item->flags & 0x01) != 0)
        {
            trigger_voice_parameter(context);
        }
        else
        {
            send_trigger_action(selected_item->id, selected_item->title, NULL);
        }
    }
}

static void configure_buttons(void* context)
{
    window_single_repeating_click_subscribe(BUTTON_ID_UP, 100, on_button_up_pressed);
    window_single_repeating_click_subscribe(BUTTON_ID_DOWN, 100, on_button_down_pressed);
    window_single_click_subscribe(BUTTON_ID_SELECT, on_button_select_pressed);
}

void window_action_list_show(uint8_t directory_id)
{
    Window* window = window_create();

    WindowActionList* window_action_list = malloc(sizeof(WindowActionList));
    window_action_list->directory_id = directory_id;
    window_set_user_data(window, window_action_list);

    window_set_window_handlers(window, (WindowHandlers)
    {
        .load = window_load,
        .unload = window_unload,
        .appear = window_show,
        .disappear = window_hide
    });
    const bool animated = true;
    window_stack_push(window, animated);
}

static void load_menu(WindowActionList* window)
{
    ActionListBucket* current_menu_data = &window->current_menu_data;
    uint8_t tmp[PERSIST_DATA_MAX_LENGTH];

    if (bucket_sync_load_bucket(window->directory_id, tmp))
    {
        const uint8_t count = tmp[0];
        if (count == 0 && window->directory_id == 1)
        {
            window_status_show_empty();
            return;
        }
        current_menu_data->count = count;

        int position = 1;
        for (uint8_t i = 0; i < count; i++)
        {
            current_menu_data->data[i].id = read_uint16_from_byte_array(tmp, position);
            position += 2;

            current_menu_data->data[i].target_directory = tmp[position++];
            current_menu_data->data[i].flags = tmp[position++];

            const char* title = strcpy(current_menu_data->data[i].title, (char*)&tmp[position]);
            position += strlen(title) + 1;
        }
        menu_layer_reload_data(window->menu);
    }
    else if (window->directory_id == 1)
    {
        window_status_show_empty();
    }
}
