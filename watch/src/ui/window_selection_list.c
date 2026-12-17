#include "window_selection_list.h"
#include "pebble.h"
#include "../connection/packets.h"
#include "commons/connection/bluetooth.h"
#include "layers/status_bar.h"


static void configure_buttons(void* context);

static uint8_t num_items;
static char* item_start_pointers[UINT8_MAX];
static char* items;

static GFont cell_font;
static int16_t cell_size;
static int16_t cell_vertical_padding;
static const int16_t CELL_HORIZONTAL_PADDING = 8;

static MenuLayer* menu_layer;
static CustomStatusBarLayer* status_bar_layer;

static uint16_t menu_get_num_rows_callback(MenuLayer* me, uint16_t section_index, void* data)
{
    return num_items;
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
    const char* text = item_start_pointers[row];

    box.origin.x += CELL_HORIZONTAL_PADDING;
    box.origin.y += cell_vertical_padding;
    box.size.w -= CELL_HORIZONTAL_PADDING * 2;
    box.size.h -= cell_vertical_padding * 2;

    graphics_draw_text(ctx, text, cell_font, box, GTextOverflowModeTrailingEllipsis, GTextAlignmentLeft, NULL);
}

// ReSharper disable once CppParameterMayBeConstPtrOrRef
static void window_load(Window* window)
{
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

    Layer* window_layer = window_get_root_layer(window);
    const GRect screen_bounds = layer_get_bounds(window_layer);
    status_bar_layer = custom_status_bar_layer_create(screen_bounds);
    const GRect status_bar_bounds = layer_get_bounds(status_bar_layer->layer);

    menu_layer = menu_layer_create(
        GRect(
            0,
            status_bar_bounds.size.h,
            screen_bounds.size.w,
            screen_bounds.size.h - status_bar_bounds.size.h
        )
    );

    menu_layer_set_callbacks(menu_layer,
                             NULL,
                             (MenuLayerCallbacks)
    {
        .get_num_rows = menu_get_num_rows_callback,
        .draw_row = menu_draw_row_callback,
        .get_cell_height = menu_get_cell_height_callback
    });

    layer_add_child(window_layer, menu_layer_get_layer(menu_layer));
    layer_add_child(window_layer, status_bar_layer->layer);

    window_set_click_config_provider_with_context(window, configure_buttons, NULL);
}

static void window_unload(Window* window)
{
    menu_layer_destroy(menu_layer);
    window_destroy(window);
    free(items);
}

static void window_show(Window* window)
{
    custom_status_bar_set_active(status_bar_layer, true);
}

static void window_hide(Window* window)
{
    custom_status_bar_set_active(status_bar_layer, false);
}

static void on_button_up_pressed(ClickRecognizerRef recognizer, void* context)
{
    const MenuIndex index = menu_layer_get_selected_index(menu_layer);

    if (index.row == 0)
    {
        const uint8_t last_index = num_items - 1;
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
    const MenuIndex index = menu_layer_get_selected_index(menu_layer);
    const uint8_t last_index = num_items - 1;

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

static void on_selection_result(bool success)
{
    if (success)
    {
        vibes_short_pulse();
        window_stack_pop_all(true);
    }
    else
    {
        vibes_double_pulse();
    }
}

static void on_button_select_pressed(ClickRecognizerRef recognizer, void* context)
{
    bluetooth_register_sending_finish(on_selection_result);
    const MenuIndex index = menu_layer_get_selected_index(menu_layer);
    send_list_item_selected(index.row);
}

static void configure_buttons(void* context)
{
    window_single_repeating_click_subscribe(BUTTON_ID_UP, 100, on_button_up_pressed);
    window_single_repeating_click_subscribe(BUTTON_ID_DOWN, 100, on_button_down_pressed);
    window_single_click_subscribe(BUTTON_ID_SELECT, on_button_select_pressed);
}

void window_selection_list_show(const DictionaryIterator* data)
{
    Window* window = window_create();

    const Tuple* data_entry = dict_find(data, 1);
    const size_t total_size_of_texts = data_entry->length - 1;
    const uint8_t* data_texts = data_entry->value->data;

    num_items = data_texts[0];
    items = malloc(total_size_of_texts);
    memcpy(items, data_texts + 1, total_size_of_texts);

    char* current_position = items;
    for (int i = 0; i < num_items; i++)
    {
        item_start_pointers[i] = current_position;
        const size_t len = strlen(current_position);
        current_position += len + 1;
    }

    window_set_window_handlers(window, (WindowHandlers)
    {
        .load = window_load,
        .unload = window_unload,
        .appear = window_show,
        .disappear = window_hide
    });

    window_stack_pop_all(false);
    window_stack_push(window, true);
}
