#if defined(__INTELLISENSE__) || !defined(USE_CPP20_MODULES)
#include <vulkan/vulkan_raii.hpp>
#else
import vulkan_hpp;
#endif

#define GLFW_INCLUDE_VULKAN
#include <GLFW/glfw3.h>

#include <iostream>
#include <stdexcept>
#include <cstdlib>

constexpr uint32_t WIDTH = 800;
constexpr uint32_t HEIGHT = 600;

namespace {
	class HelloTriangleApplication
	{
	public:
		void run()
		{
			initWindow();
			initVulkan();
			mainLoop();
			cleanUp();
		}

	private:
		GLFWwindow* window = nullptr;

		vk::raii::Context context;
		vk::raii::Instance instance = nullptr;

		void initWindow()
		{
			if ( !glfwInit() )
			{
				fprintf(stderr, "Failed to initialize the glfw library.\n");
				return;
			}

			// prevent glfw to create an opengl context
			glfwWindowHint(GLFW_CLIENT_API, GLFW_NO_API);

			// TODO: we desable resizing our window for now, but we are
			// going to enable it later.
			glfwWindowHint(GLFW_RESIZABLE, GLFW_FALSE);

			// we create the window.
			window = glfwCreateWindow(WIDTH, HEIGHT, "vulkan tutorial", nullptr, nullptr);
			if (window == nullptr)
			{
				fprintf(stderr, "Failed to create a glfw window\n");
				return;
			}

		}

		// we initialize the vulkan library by creating an instance that will allow us to
		// communicate with the vulkan library. It is the connection between the application and the vulkan library.
		void createInstance()
		{
			vk::ApplicationInfo appInfo{ };
			appInfo.pApplicationName = "hello triangle";
			appInfo.applicationVersion = VK_MAKE_VERSION( 1, 0, 0 );
			appInfo.pEngineName = "No Engine";
			appInfo.engineVersion = VK_MAKE_VERSION( 1, 0, 0 );
			appInfo.applicationVersion = vk::ApiVersion14;


			// get the extension supported by the instance.
			uint32_t glfwExtensionCount = 0;
			auto glfwExtensions = glfwGetRequiredInstanceExtensions(&glfwExtensionCount);

			// we get the properties of those extensions.
			auto extensionProperties = context.enumerateInstanceExtensionProperties();
			for (uint32_t i = 0; i < glfwExtensionCount; i++)
			{
				if ( std::ranges::none_of(extensionProperties, [glfwExtension = glfwExtensions[i]](auto const & extensionProperty)
				                          { return strcmp(extensionProperty.extensionName, glfwExtension) == 0; }))
				{
					throw std::runtime_error("Required GLFW extension not supported: " + std::string(glfwExtensions[i]));
				}
			}
			std::cout << "available extensions:\n";

			for (const auto& extension : extensionProperties) {
				std::cout << '\t' << extension.extensionName << '\n';
			}

		vk::InstanceCreateInfo createInfo { };
			createInfo.pApplicationInfo = &appInfo;
			createInfo.enabledExtensionCount = glfwExtensionCount;
			createInfo.ppEnabledExtensionNames = glfwExtensions;



			// create a vulkan instance.
			instance = vk::raii::Instance(context, createInfo);

		}

		void initVulkan()
		{
			createInstance();
		}

		void mainLoop()
		{
			// run until the window is close.
			while (!glfwWindowShouldClose(window))
			{
				glfwPollEvents();
			}
		}

		void cleanUp()
		{
			glfwDestroyWindow(window);

			glfwTerminate();
		}
	};
}

int main()
{
	try
	{
		HelloTriangleApplication app;
		app.run();
	}
	catch (const std::exception& e)
	{
		std::cerr << e.what() << std::endl;
		return EXIT_FAILURE;
	}
	
	return EXIT_SUCCESS;
}
