# Meshy AI 이미지 모델 가져오기

## API 키 연결

Meshy 웹에서 **Developer Platform → API Keys → Create API Key**를 열어 키를 발급합니다. 키는 Windows의 **계정의 환경 변수 편집 → 사용자 변수**에 이름 `MESHY_API_KEY`로 추가합니다. 에디터는 실행 환경이나 Windows 사용자 변수에서 키를 읽습니다. [Meshy API Keys](https://www.meshy.ai/developers/keys)

Meshy에서 개인 API 키를 발급하려면 API를 지원하는 유료 플랜이 필요합니다. 새 모델 생성은 API 크레딧을 사용합니다. [Meshy API 안내](https://docs.meshy.ai/en/api/quick-start)

## 에디터에서 생성

1. `IsekaiClass.uproject`를 엽니다. 작업 중인 에디터에 메뉴가 아직 없으면 에디터를 다시 엽니다.
2. 언리얼 상단 **Tools → Meshy AI → 이미지로 3D 모델 만들기**를 고릅니다. Tools 메뉴의 **Meshy AI** 영역에 생성과 기존 작업 가져오기가 있습니다.
3. 파일 선택 버튼으로 20MB 이하의 PNG, JPG, JPEG 또는 WebP 이미지를 고릅니다. 목표 삼각형 수는 기본 30,000개이며 생성 결과는 이미지와 형상에 따라 달라집니다.
4. **OK**를 누르면 이미지를 Meshy로 보내고 Output Log에 작업 ID와 진행률을 표시합니다. 모델이 준비되면 텍스처를 포함한 GLB를 내려받아 콘텐츠 브라우저에서 정적 메시를 선택합니다.

- 언리얼 에셋은 `/Game/IsekaiClass/Items/Meshy` 아래에 작업별 폴더로 저장됩니다. 레벨에 배치하려면 콘텐츠 브라우저에서 메시를 끌어 놓습니다.
- 원본 GLB는 `Saved/Meshy`에 보관됩니다. 에디터를 닫았거나 가져오기에 실패했으면 **같은 작업 ID**를 **기존 Meshy 작업 가져오기**에 넣으세요. 최근 작업 ID는 자동으로 채워집니다. 진행 확인과 다운로드를 이어서 처리합니다.
- 생성 요청을 보낸 뒤 네트워크가 끊겨 작업 ID를 받지 못한 경우 Meshy 웹의 **Request Logs**에서 생성 여부와 작업 ID를 먼저 확인하세요.

이 도구는 이미지에서 텍스처가 포함된 정적 메시를 가져오는 흐름입니다. 자동 리깅과 애니메이션이 필요한 캐릭터는 Meshy의 별도 리깅 절차를 사용합니다. [Meshy Image to 3D API](https://docs.meshy.ai/en/api/image-to-3d)
