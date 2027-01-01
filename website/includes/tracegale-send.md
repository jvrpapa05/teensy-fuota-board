1. **Get the API token.** In the web app, choose your name at the foot of the sidebar, then **Your account**. Beside **API tokens**, choose **New token**.

    ![The page Your account, with the button New token marked](../assets/web/account-tokens.png){ .shot width="640" }

1. Enter a name such as `Arduino`. Choose **Read and write** for **Crashes** and also for **Updates**, which the picture still has at **None**. Then
   **Create token**. Your account must have the role **Operator**.

    ![The form for a new token, with Crashes, Updates and Create token marked](../assets/web/token-form.png){ .shot width="480" }

1. Copy the token. It is shown only once, and ends after the time that you chose, such as 90 days.

    ![The new API token](../assets/web/token-created.png){ .shot width="640" }

1. **Add it to your sketch.** Paste it into the tab `tracegale_upload.h`, and say who gets a rollout: `""` is for all boards. In an older sketch, make this tab first, with these lines:

    ``` cpp
    #define TRACEGALE_API_TOKEN "tg_..."
    #define TRACEGALE_ROLLOUT_COHORT ""
    ```

    ![The tab tracegale_upload.h, with the lines of the API token and of the cohort marked](../assets/tracegale/api-token.png){ .shot width="640" }

1. Under **Tools > Programmer**, choose one. This is only a setting, and sends nothing yet:

    | | |
    | --- | --- |
    | **Tracegale: upload** | Only uploads. You start the rollout in the web app, under **Updates** |
    | **Tracegale: upload and rollout** | Also starts the rollout, and ends your earlier ones to the same boards |

    ![The Tools menu, with Tracegale: upload and rollout marked](../assets/tracegale/programmer.png){ .shot width="640" }

1. Click **Sketch > Upload Using Programmer**, each time that you want to send an update.

    ![The Sketch menu, with Upload Using Programmer marked](../assets/tracegale/upload-using-programmer.png){ .shot width="600" }

