#ifndef MANGO_NETWORKPANEL_H
#define MANGO_NETWORKPANEL_H

#include "EditorPanel.h"
#include "EditorEvents.h"

namespace tomato
{
	class NetworkPanel : public EditorPanel
	{
	public:
		NetworkPanel(float width, float height, float x, float y);

		void Draw(EditorContext&) override;
		const char* GetName() const { return "NetworkPanel"; }

		void OnSetOpen(const Event::OnShowNetworkHUD& event);

	private:
		void DrawNetworkModeButton(EditorContext&);
		void DrawClientModeButton(EditorContext&);
		void DrawServerModeButton(EditorContext&);
		void DrawHostModeButton(EditorContext&);

	private:
		bool client{ false };
		bool server{ false };
	};
}
#endif // !MANGO_NETWORKPANEL_H
